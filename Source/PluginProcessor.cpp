#include "PluginProcessor.h"
#include "PianoKeyboardGeometry.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>

   #if JUCE_MAC
    #include <dlfcn.h>
   #endif

namespace
{
    constexpr int kDemoRandomGroupCount = 3;

    // Folder pustaka dianggap valid bila berisi Samples atau Assets.
    bool isUsableLibraryRoot(const juce::File& root)
    {
        return root.getChildFile("Samples").isDirectory()
            || root.getChildFile("Assets").isDirectory();
    }

   #if JUCE_MAC
    // Di macOS, File::currentExecutableFile saat plugin dimuat DAW menunjuk ke
    // executable host (Logic/GarageBand/dll), bukan ke bundle plugin. dladdr
    // memberi path binary modul ini (aplikasi, VST3, atau AU) sehingga folder
    // Resources di dalam bundle bisa ditemukan.
    juce::File getBundleResourcesFromModulePath()
    {
        Dl_info info {};
        if (dladdr(reinterpret_cast<const void*>(&getBundleResourcesFromModulePath), &info) != 0
            && info.dli_fname != nullptr)
        {
            const juce::File moduleFile(juce::String::fromUTF8(info.dli_fname));
            return moduleFile.getParentDirectory().getSiblingFile("Resources");
        }
        return {};
    }
   #endif

    std::unique_ptr<juce::XmlElement> readSettingsXml()
    {
        const auto f = VLTSadalarasAudioProcessor::getUserSettingsFile();
        if (!f.existsAsFile())
            return nullptr;
        auto xml = juce::XmlDocument::parse(f);
        if (xml == nullptr || !xml->hasTagName("VLTSadalarasSettings"))
            return nullptr;
        return xml;
    }

    std::unique_ptr<juce::XmlElement> loadOrCreateSettingsXml()
    {
        if (auto xml = readSettingsXml())
            return xml;
        return std::make_unique<juce::XmlElement>("VLTSadalarasSettings");
    }

    void writeSettingsXml(const juce::XmlElement& xml)
    {
        auto f = VLTSadalarasAudioProcessor::getUserSettingsFile();
        f.getParentDirectory().createDirectory();
        xml.writeTo(f);
    }

    // Mode Otomatis: perkusi/kolotomis/vokal diputar penuh (One-Shot), melodis mengikuti lepas tuts (Klasik).
    bool isSmartOneShotInstrument(InstrumentId inst) noexcept
    {
        return inst == InstrumentId::Kendang || inst == InstrumentId::Ketipung
            || inst == InstrumentId::Gong || inst == InstrumentId::Kethuk
            || inst == InstrumentId::Senggak;
    }

    // Kunci metadata pad: "<folder instrumen>/<keyId>" agar stabil walau urutan pad berubah.
    juce::String padMetaKeyFor(InstrumentId inst, const juce::String& alat, const juce::String& keyId)
    {
        juce::String instKey = InstrumentModel::getInfo(inst).folderName;
        if (inst == InstrumentId::Lainnya && alat.trim().isNotEmpty())
            instKey = "lainnya/" + alat.trim().toLowerCase();
        return instKey + "/" + keyId;
    }
}

VLTSadalarasAudioProcessor::VLTSadalarasAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout()),
      presetManager(apvts),
      samplingSession(SessionTemplateIO::createEmptyTemplate()),
      libraryRoot(detectDefaultLibraryRoot())
{
    for (int i = 0; i < kMidiLearnParamCount; ++i)
    {
        midiLearnCc[static_cast<size_t>(i)].store(kMidiLearnNoCc);
        midiLearnParamPtrs[static_cast<size_t>(i)] =
            apvts.getParameter(midiLearnParamIds()[i]);
    }
    for (auto& ccOwner : midiLearnCcToParam)
        ccOwner.store(-1);

    // Setelan pengguna: metadata Sample Start / mode putar per pad dan grup Demo Acak.
    {
        const juce::ScopedLock lock(settingsLock);
        if (auto xml = readSettingsXml())
        {
            for (auto* child : xml->getChildWithTagNameIterator("PadMeta"))
            {
                const juce::String k = child->getStringAttribute("key");
                if (k.isEmpty())
                    continue;
                PadPlaybackMeta m;
                m.startMs = static_cast<float>(child->getDoubleAttribute("startMs", -1.0));
                m.mode = juce::jlimit(-1, 1, child->getIntAttribute("mode", -1));
                m.sourceBpm = static_cast<float>(child->getDoubleAttribute("sourceBpm", -1.0));
                m.stretchMode = juce::jlimit(-1, 1, child->getIntAttribute("stretchMode", -1));
                if (m.sourceBpm < 0.0f)
                    m.sourceBpm = -1.0f;
                else if (m.sourceBpm > 0.0f)
                    m.sourceBpm = juce::jlimit(20.0f, 300.0f, m.sourceBpm);
                padMeta[k] = m;
            }
            for (auto* child : xml->getChildWithTagNameIterator("HiddenSample"))
                hiddenSamplePaths.add(child->getStringAttribute("path"));
            demoRandomGroupEnabled[0] = !xml->hasAttribute("demoRandomSesi") || xml->getBoolAttribute("demoRandomSesi", true);
            demoRandomGroupEnabled[1] = !xml->hasAttribute("demoRandomRec") || xml->getBoolAttribute("demoRandomRec", true);
            demoRandomGroupEnabled[2] = !xml->hasAttribute("demoRandomPad") || xml->getBoolAttribute("demoRandomPad", true);
        }
    }

    followHostTransport.store(getAppSetting("tempoFollowHost", "1") != "0");
    demoPlayer.setFollowHostTransport(followHostTransport.load());

    presetManager.ensureFactoryPresets(getPresetsDirectory());

    // Sesi milik pengguna (folder Documents) didahulukan; template bawaan hanya dipakai bila
    // belum ada sesi lain, supaya memasang ulang aplikasi tidak menimpa pekerjaan pengguna.
    {
        juce::File newest;
        bool newestIsTemplate = true;
        for (const auto& dir : { getUserSessionsDirectory(), getLibraryRoot().getChildFile("Sessions") })
        {
            if (!dir.isDirectory())
                continue;
            juce::Array<juce::File> files;
            dir.findChildFiles(files, juce::File::findFiles, false, "*.xlsx;*.csv");
            for (const auto& f : files)
            {
                const bool isTemplate = f.getFileName().startsWithIgnoreCase("TEMPLATE");
                const bool better = newest == juce::File()
                    || (newestIsTemplate && !isTemplate)
                    || (newestIsTemplate == isTemplate
                        && f.getLastModificationTime() > newest.getLastModificationTime());
                if (better)
                {
                    newest = f;
                    newestIsTemplate = isTemplate;
                }
            }
            if (!newestIsTemplate)
                break; // sesi pengguna di folder pertama sudah cukup
        }

        if (newest != juce::File())
        {
            juce::String err;
            if (newest.hasFileExtension(".xlsx"))
                SessionTemplateIO::loadFromXlsx(newest, samplingSession, err);
            else
                SessionTemplateIO::loadFromCsv(newest, samplingSession, err);
        }
    }

    demoReadThread.startThread();
    recorderThread.startThread();
    demoPlayer.setLooping(true);
    reloadActiveBank();
}

VLTSadalarasAudioProcessor::~VLTSadalarasAudioProcessor()
{
    stopAllDemoAndPreview();
    audioDemoPlayer.releaseResources();
    sessionPreviewPlayer.releaseResources();
    stopRecordingWav();
    recorderThread.stopThread(1500);
    demoReadThread.stopThread(1500);
}

// Documents sering dialihkan ke OneDrive/iCloud atau dikunci (Controlled Folder Access).
// Bila folder itu tidak bisa dibuat atau ditulisi, pakai folder data aplikasi.
juce::File VLTSadalarasAudioProcessor::getUserSessionsDirectory()
{
    static const juce::File chosen = []
    {
        const auto docs = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                              .getChildFile("VLT Sadalaras")
                              .getChildFile("Sessions");
        if (docs.createDirectory().wasOk() && docs.hasWriteAccess())
            return docs;
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("VLT Sadalaras")
                   .getChildFile("Sessions");
    }();
    return chosen;
}

juce::File VLTSadalarasAudioProcessor::getUserRecordingsDirectory()
{
    static const juce::File chosen = []
    {
        const auto docs = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                              .getChildFile("VLT Sadalaras")
                              .getChildFile("Recordings");
        if (docs.createDirectory().wasOk() && docs.hasWriteAccess())
            return docs;
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("VLT Sadalaras")
                   .getChildFile("Recordings");
    }();
    return chosen;
}

juce::File VLTSadalarasAudioProcessor::getUserSettingsFile()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
               .getChildFile("VLT Sadalaras")
               .getChildFile("settings.xml");
}

bool VLTSadalarasAudioProcessor::shouldAutoShowTutorial() const
{
    const auto f = getUserSettingsFile();
    if (!f.existsAsFile())
        return true;
    if (auto xml = juce::XmlDocument::parse(f))
        return !xml->getBoolAttribute("tutorialCompleted", false);
    return true;
}

void VLTSadalarasAudioProcessor::setTutorialCompleted(bool completed)
{
    const auto f = getUserSettingsFile();
    f.getParentDirectory().createDirectory();
    std::unique_ptr<juce::XmlElement> xml = f.existsAsFile()
                                                ? juce::XmlDocument::parse(f)
                                                : nullptr;
    if (xml == nullptr)
        xml = std::make_unique<juce::XmlElement>("VLTSadalarasSettings");
    xml->setAttribute("tutorialCompleted", completed);
    xml->writeTo(f);
}

bool VLTSadalarasAudioProcessor::saveSessionAutosave()
{
    juce::String err;
    return SessionTemplateIO::saveToCsv(getUserSessionsDirectory().getChildFile("SESI_TERAKHIR.csv"),
                                        samplingSession, err);
}

juce::String VLTSadalarasAudioProcessor::moveSlot(int fromIndex, int toIndex)
{
    juce::StringArray order;
    int instIdx = 0;
    bool pianoLayout = false;
    {
        const juce::ScopedLock lock(bankLock);
        if (activeBank == nullptr)
            return "Instrumen belum siap.";
        instIdx = static_cast<int>(activeBank->instrument);
        const int n = static_cast<int>(activeBank->slots.size());
        if (fromIndex < 0 || fromIndex >= n || toIndex < 0 || toIndex >= n || fromIndex == toIndex)
            return {};
        for (const auto& s : activeBank->slots)
            order.add(s.keyId);
        const juce::String moved = order[fromIndex];
        order.remove(fromIndex);
        order.insert(toIndex, moved);
        pianoLayout = activePianoLayout;
    }

    // Simpan keadaan sebelum reorder agar Ctrl+Z bisa mengurungkan.
    auto snap = captureSnapshot();

    if (pianoLayout)
    {
        // Tampilan piano diurutkan berdasarkan nada MIDI (pitch), jadi menggeser
        // "urutan slot" tidak terlihat efeknya. Geser di piano berarti memindahkan
        // rekaman dari nada asal ke nada tujuan: pad asal jadi kosong, pad tujuan
        // menerima seluruh variasi. Urutan tuts tetap pitch A0-C8.
        const int fromNote = [&]
        {
            const juce::ScopedLock lock(bankLock);
            return activeBank != nullptr && fromIndex < static_cast<int>(activeBank->slots.size())
                       ? activeBank->slots[static_cast<size_t>(fromIndex)].midiNote : -1;
        }();
        const int toNote = [&]
        {
            const juce::ScopedLock lock(bankLock);
            return activeBank != nullptr && toIndex < static_cast<int>(activeBank->slots.size())
                       ? activeBank->slots[static_cast<size_t>(toIndex)].midiNote : -1;
        }();
        if (fromNote < 0 || toNote < 0)
            return {};
        return moveRecordings(fromNote, toNote);
    }

    {
        const juce::ScopedLock lock(bankLock);
        padOrder[instIdx] = order;
    }
    undoStack.push_back(std::move(snap));
    if (undoStack.size() > 30)
        undoStack.erase(undoStack.begin());

    saveSessionAutosave();
    reloadActiveBank();
    return {};
}

// ---------------------------------------------------------------------------
// Alat tambahan dan CRUD pad
// ---------------------------------------------------------------------------
namespace
{
    juce::String slugOf(const juce::String& s)
    {
        juce::String out;
        for (auto c : s.toLowerCase())
            out << (juce::CharacterFunctions::isLetterOrDigit(c) ? juce::String::charToString(c) : juce::String("_"));
        return out;
    }

    struct PadContext
    {
        InstrumentId inst = InstrumentId::Kendang;
        Laras laras = Laras::Slendro;
        bool usesLaras = false;
        juce::String alat;
    };

    juce::String rowInstrumentName(const PadContext& c)
    {
        if (c.inst == InstrumentId::Lainnya)
            return c.alat.isNotEmpty() ? c.alat : juce::String("LAINNYA");
        return juce::String(InstrumentModel::getInfo(c.inst).displayName).toUpperCase();
    }

    bool rowBelongsToSlot(const SamplingSessionRow& r, const PadContext& c, const SampleSlot& slot)
    {
        if (!InstrumentModel::sessionNameMatchesInstrument(c.inst, r.instrumen))
            return false;
        if (c.inst == InstrumentId::Lainnya && c.alat.isNotEmpty() && !r.instrumen.trim().equalsIgnoreCase(c.alat))
            return false;
        const juce::String t = r.teknikArtikulasi.trim();
        if (t.isEmpty())
            return false;
        if (c.usesLaras)
            return t.equalsIgnoreCase(slot.keyId) || t.startsWithIgnoreCase(slot.keyId + "_") || t.equalsIgnoreCase(slot.label);
        const juce::String label = (c.inst == InstrumentId::Lainnya && c.alat.isEmpty())
                                       ? r.instrumen.trim() + " - " + t : t;
        // Kunci midi_<n> (input tuts piano 88): cocokkan langsung dengan kunci nada.
        if (SampleBankLoader::midiNoteFromCustomKeyId(slot.keyId) >= 0)
            return t.equalsIgnoreCase(slot.keyId);
        return label.toLowerCase().replaceCharacter(' ', '_') == slot.keyId;
    }

    // Pad bawaan yang masih kosong (Dung, Tak, ...) hanya muncul selama sesi belum punya baris untuk instrumen itu.
    // Sebelum sesi diubah dari jendela utama, jadikan pad-pad itu baris sesi supaya tidak hilang.
    void materializePlaceholders(SamplingSession& session, const PadContext& c, const LoadedInstrumentBank& bank)
    {
        if (c.usesLaras || c.inst == InstrumentId::Lainnya)
            return;
        std::vector<SamplingSessionRow> add;
        for (const auto& slot : bank.slots)
        {
            if (!slot.variations.empty())
                continue;
            bool owned = false;
            for (const auto& r : session.rows)
                if (rowBelongsToSlot(r, c, slot)) { owned = true; break; }
            if (owned)
                continue;
            SamplingSessionRow row;
            row.instrumen = rowInstrumentName(c);
            row.laras = "Non-Laras";
            row.teknikArtikulasi = slot.label;
            add.push_back(std::move(row));
        }
        for (auto& row : add)
        {
            row.no = juce::String(session.rows.size() + 1);
            session.rows.push_back(std::move(row));
        }
    }

    bool isAudioFile(const juce::File& f)
    {
        return f.existsAsFile() && (f.hasFileExtension("wav") || f.hasFileExtension("aif")
                                    || f.hasFileExtension("aiff") || f.hasFileExtension("flac"));
    }
}

VLTSadalarasAudioProcessor::SessionSnapshot VLTSadalarasAudioProcessor::captureSnapshot() const
{
    SessionSnapshot snap;
    snap.rows = samplingSession.rows;
    {
        const juce::ScopedLock lock(settingsLock);
        snap.hiddenSamplePaths = hiddenSamplePaths;
    }
    const juce::ScopedLock lock(bankLock);
    for (int i = 0; i < InstrumentModel::kInstrumentCount; ++i)
        snap.padOrder[i] = padOrder[i];
    snap.alat = lainnyaAlat;
    return snap;
}

void VLTSadalarasAudioProcessor::commitPadEdit(SessionSnapshot&& before)
{
    undoStack.push_back(std::move(before));
    if (undoStack.size() > 30)
        undoStack.erase(undoStack.begin());
    saveSessionAutosave();
    reloadActiveBank();
}

bool VLTSadalarasAudioProcessor::canUndoPadEdit() const
{
    return !undoStack.empty();
}

juce::String VLTSadalarasAudioProcessor::undoPadEdit()
{
    if (undoStack.empty())
        return "Tidak ada perubahan pad yang bisa diurungkan.";
    auto snap = std::move(undoStack.back());
    undoStack.pop_back();
    samplingSession.rows = std::move(snap.rows);
    {
        const juce::ScopedLock lock(bankLock);
        for (int i = 0; i < InstrumentModel::kInstrumentCount; ++i)
            padOrder[i] = snap.padOrder[i];
        lainnyaAlat = snap.alat;
    }
    if (snap.hiddenSamplePaths != hiddenSamplePaths)
    {
        // Urungkan juga daftar berkas Samples yang disembunyikan.
        const juce::ScopedLock lock(settingsLock);
        hiddenSamplePaths = snap.hiddenSamplePaths;
        auto xml = loadOrCreateSettingsXml();
        for (int i = xml->getNumChildElements() - 1; i >= 0; --i)
            if (auto* c = xml->getChildElement(i); c != nullptr && c->hasTagName("HiddenSample"))
                xml->removeChildElement(c, true);
        for (const auto& p : hiddenSamplePaths)
        {
            auto* e = xml->createNewChildElement("HiddenSample");
            e->setAttribute("path", p);
        }
        writeSettingsXml(*xml);
    }
    saveSessionAutosave();
    reloadActiveBank();
    return {};
}

juce::String VLTSadalarasAudioProcessor::activeImageKey() const
{
    const juce::ScopedLock lock(bankLock);
    if (loadedInstrument == InstrumentId::Lainnya)
        return lainnyaAlat;
    return InstrumentModel::getInfo(loadedInstrument).folderName;
}

bool VLTSadalarasAudioProcessor::hasUserInstrumentImage() const
{
    const auto key = activeImageKey();
    return key.isNotEmpty() && getAlatImageFile(key).existsAsFile();
}

void VLTSadalarasAudioProcessor::clearInstrumentImage()
{
    const auto key = activeImageKey();
    if (key.isNotEmpty())
        for (const char* ext : { ".png", ".jpg", ".jpeg" })
            getUserAlatDirectory().getChildFile(slugOf(key) + ext).deleteFile();
}

juce::String VLTSadalarasAudioProcessor::setInstrumentImage(const juce::File& image)
{
    const auto key = activeImageKey();
    if (key.isEmpty())
        return "Pilih satu alat tambahan dulu, lalu ganti fotonya.";
    if (!image.existsAsFile() || !(image.hasFileExtension("png") || image.hasFileExtension("jpg") || image.hasFileExtension("jpeg")))
        return "Foto harus berupa berkas .png atau .jpg.";
    clearInstrumentImage();
    getUserAlatDirectory().createDirectory();
    const auto dest = getUserAlatDirectory().getChildFile(slugOf(key) + image.getFileExtension().toLowerCase());
    if (!image.copyFileTo(dest))
        return "Foto gagal disalin ke " + dest.getFullPathName();
    return {};
}

juce::File VLTSadalarasAudioProcessor::getUserAlatDirectory()
{
    return getUserSessionsDirectory().getSiblingFile("Alat");
}

juce::String VLTSadalarasAudioProcessor::getLainnyaAlat() const
{
    const juce::ScopedLock lock(bankLock);
    return lainnyaAlat;
}

void VLTSadalarasAudioProcessor::setLainnyaAlat(const juce::String& alatName)
{
    {
        const juce::ScopedLock lock(bankLock);
        lainnyaAlat = alatName.trim();
    }
    reloadActiveBank();
}

juce::StringArray VLTSadalarasAudioProcessor::getLainnyaAlatNames() const
{
    juce::StringArray names;
    for (const auto& r : samplingSession.rows)
        if (InstrumentModel::sessionNameMatchesInstrument(InstrumentId::Lainnya, r.instrumen))
            names.addIfNotAlreadyThere(r.instrumen.trim(), true);
    return names;
}

juce::File VLTSadalarasAudioProcessor::getAlatImageFile(const juce::String& alatName) const
{
    for (const char* ext : { ".png", ".jpg", ".jpeg" })
    {
        const auto f = getUserAlatDirectory().getChildFile(slugOf(alatName) + ext);
        if (f.existsAsFile())
            return f;
    }
    return {};
}

juce::String VLTSadalarasAudioProcessor::getAppSetting(const juce::String& key, const juce::String& defaultValue) const
{
    const juce::ScopedLock lock(settingsLock);
    if (auto xml = readSettingsXml())
        return xml->hasAttribute(key) ? xml->getStringAttribute(key) : defaultValue;
    return defaultValue;
}

void VLTSadalarasAudioProcessor::setAppSetting(const juce::String& key, const juce::String& value)
{
    const juce::ScopedLock lock(settingsLock);
    auto xml = loadOrCreateSettingsXml();
    xml->setAttribute(key, value);
    writeSettingsXml(*xml);
}

void VLTSadalarasAudioProcessor::hideSampleFiles(const juce::Array<juce::File>& files)
{
    if (files.isEmpty())
        return;
    {
        const juce::ScopedLock lock(settingsLock);
        auto xml = loadOrCreateSettingsXml();
        for (const auto& f : files)
        {
            const juce::String p = f.getFullPathName();
            if (p.isEmpty() || hiddenSamplePaths.contains(p))
                continue;
            hiddenSamplePaths.add(p);
            auto* e = xml->createNewChildElement("HiddenSample");
            e->setAttribute("path", p);
        }
        writeSettingsXml(*xml);
    }
    reloadActiveBank();
}

void VLTSadalarasAudioProcessor::hideSampleFile(const juce::File& file)
{
    hideSampleFiles(juce::Array<juce::File>{ file });
}

PadPlaybackMeta VLTSadalarasAudioProcessor::getPadPlaybackMetaForSlot(int slotIndex) const
{
    PadPlaybackMeta result;
    auto bank = getActiveBankSnapshot();
    if (bank == nullptr || slotIndex < 0 || slotIndex >= static_cast<int>(bank->slots.size()))
        return result;

    juce::String alat;
    {
        const juce::ScopedLock lock(bankLock);
        alat = lainnyaAlat;
    }
    const auto key = padMetaKeyFor(bank->instrument, alat, bank->slots[static_cast<size_t>(slotIndex)].keyId);
    const juce::ScopedLock lock(settingsLock);
    const auto it = padMeta.find(key);
    return it != padMeta.end() ? it->second : result;
}

juce::String VLTSadalarasAudioProcessor::setPadPlaybackForSlot(int slotIndex, float startMsOverride, int modeOverride,
                                                              float sourceBpmOverride, int stretchModeOverride)
{
    auto bank = getActiveBankSnapshot();
    if (bank == nullptr || slotIndex < 0 || slotIndex >= static_cast<int>(bank->slots.size()))
        return "Pad tidak ditemukan.";

    juce::String alat;
    {
        const juce::ScopedLock lock(bankLock);
        alat = lainnyaAlat;
    }
    const auto key = padMetaKeyFor(bank->instrument, alat, bank->slots[static_cast<size_t>(slotIndex)].keyId);

    {
        const juce::ScopedLock lock(settingsLock);
        PadPlaybackMeta m;
        m.startMs = startMsOverride < 0.0f ? -1.0f : juce::jlimit(0.0f, 1000.0f, startMsOverride);
        m.mode = juce::jlimit(-1, 1, modeOverride);
        if (sourceBpmOverride < 0.0f)
            m.sourceBpm = -1.0f; // otomatis dari nama berkas
        else if (sourceBpmOverride < 0.5f)
            m.sourceBpm = 0.0f;  // jangan ikut tempo
        else
            m.sourceBpm = juce::jlimit(20.0f, 300.0f, sourceBpmOverride);
        m.stretchMode = juce::jlimit(-1, 1, stretchModeOverride);

        if (m.startMs < 0.0f && m.mode < 0 && m.sourceBpm < 0.0f && m.stretchMode < 0)
            padMeta.erase(key);
        else
            padMeta[key] = m;

        auto xml = loadOrCreateSettingsXml();
        for (int i = xml->getNumChildElements() - 1; i >= 0; --i)
            if (auto* c = xml->getChildElement(i); c != nullptr && c->hasTagName("PadMeta"))
                xml->removeChildElement(c, true);
        for (const auto& [metaKey, meta] : padMeta)
        {
            auto* e = xml->createNewChildElement("PadMeta");
            e->setAttribute("key", metaKey);
            e->setAttribute("startMs", static_cast<double>(meta.startMs));
            e->setAttribute("mode", meta.mode);
            e->setAttribute("sourceBpm", static_cast<double>(meta.sourceBpm));
            e->setAttribute("stretchMode", meta.stretchMode);
        }
        writeSettingsXml(*xml);
    }

    reloadActiveBank();
    return {};
}

juce::String VLTSadalarasAudioProcessor::addRecordingsToSlot(int slotIndex, const juce::Array<juce::File>& files)
{
    auto snap = captureSnapshot();
    auto bank = getActiveBankSnapshot();
    if (bank == nullptr || slotIndex < 0 || slotIndex >= static_cast<int>(bank->slots.size()))
        return "Pad tidak ditemukan.";

    juce::Array<juce::File> audio;
    for (const auto& f : files)
        if (isAudioFile(f))
            audio.add(f);
    if (audio.isEmpty())
        return "Tidak ada berkas suara (.wav, .aif, .aiff, .flac) yang bisa ditambahkan.";

    const auto& slot = bank->slots[static_cast<size_t>(slotIndex)];
    const auto info = InstrumentModel::getInfo(bank->instrument);
    juce::String instrumen, teknik;
    {
        const juce::ScopedLock lock(bankLock);
        PadContext c { bank->instrument, bank->laras, info.usesLarasScale, lainnyaAlat };
        instrumen = rowInstrumentName(c);
        teknik = (info.usesLarasScale && slot.octave > 0) ? slot.keyId : slot.label;
        if (c.inst == InstrumentId::Lainnya && c.alat.isEmpty() && slot.label.contains(" - "))
        {
            instrumen = slot.label.upToFirstOccurrenceOf(" - ", false, false);
            teknik = slot.label.fromFirstOccurrenceOf(" - ", false, false);
        }
    }

    PadContext ctx;
    {
        const juce::ScopedLock lock(bankLock);
        ctx = { bank->instrument, bank->laras, info.usesLarasScale, lainnyaAlat };
    }
    materializePlaceholders(samplingSession, ctx, *bank);
    for (const auto& f : audio)
    {
        // Baris pad yang masih kosong (tanpa rekaman) diisi dulu, supaya sesi tidak punya baris ganda.
        bool filled = false;
        for (auto& existing : samplingSession.rows)
            if (existing.wavPath.trim().isEmpty() && rowBelongsToSlot(existing, ctx, slot))
            {
                existing.wavPath = f.getFullPathName();
                filled = true;
                break;
            }
        if (filled)
            continue;
        SamplingSessionRow row;
        row.no = juce::String(samplingSession.rows.size() + 1);
        row.instrumen = instrumen;
        row.laras = info.usesLarasScale ? (bank->laras == Laras::Slendro ? "Slendro" : "Pelog") : "Non-Laras";
        row.teknikArtikulasi = teknik;
        row.wavPath = f.getFullPathName();
        if (!samplingSession.rows.empty())
        {
            row.mic = samplingSession.rows.back().mic;
            row.player = samplingSession.rows.back().player;
        }
        samplingSession.rows.push_back(std::move(row));
    }
    commitPadEdit(std::move(snap));
    return {};
}

juce::String VLTSadalarasAudioProcessor::addRecordingsToMidiNote(int midiNote, const juce::Array<juce::File>& files)
{
    auto bank = getActiveBankSnapshot();
    if (bank == nullptr || !PianoKeyboardGeometry::isValidNote(midiNote))
        return "Nada piano tidak valid.";

    // Satu tuts piano = satu bunyi: berkas pertama yang dipakai.
    juce::String firstPath;
    for (const auto& f : files)
        if (isAudioFile(f))
        {
            firstPath = f.getFullPathName();
            break;
        }
    if (firstPath.isEmpty())
        return "Tidak ada berkas suara (.wav, .aif, .aiff, .flac) yang bisa ditambahkan.";
    const bool multi = [&]
    {
        int n = 0;
        for (const auto& f : files)
            if (isAudioFile(f)) ++n;
        return n > 1;
    }();

    const auto existing = bank->midiToSlotIndex.find(midiNote);
    if (existing != bank->midiToSlotIndex.end())
    {
        // Tuts sudah terdaftar: berkas baru MENGGANTI bunyi tuts ini, bukan menambah variasi.
        const auto& slot = bank->slots[static_cast<size_t>(existing->second)];
        const auto info = InstrumentModel::getInfo(bank->instrument);
        PadContext ctx;
        {
            const juce::ScopedLock lock(bankLock);
            ctx = { bank->instrument, bank->laras, info.usesLarasScale, lainnyaAlat };
        }
        auto snap = captureSnapshot();
        materializePlaceholders(samplingSession, ctx, *bank);

        bool replaced = false;
        for (auto& row : samplingSession.rows)
        {
            if (!rowBelongsToSlot(row, ctx, slot) || row.wavPath.trim().isEmpty())
                continue;
            if (!replaced)
            {
                row.wavPath = firstPath;   // ganti bunyi tuts ini
                replaced = true;
            }
            else
            {
                row.wavPath = {};          // variasi lain dilucuti: 1 tuts = 1 bunyi
            }
        }
        if (!replaced)
        {
            // Tuts terdaftar (pad bawaan) tapi belum punya baris berisi -> isi baris miliknya.
            juce::String teknik = (info.usesLarasScale && slot.octave > 0) ? slot.keyId : slot.label;
            if (SampleBankLoader::midiNoteFromCustomKeyId(slot.keyId) >= 0)
                teknik = slot.keyId;   // pad dari input tuts piano: kunci = midi_<n>
            juce::String instrumen = rowInstrumentName(ctx);
            if (ctx.inst == InstrumentId::Lainnya && ctx.alat.isEmpty() && slot.label.contains(" - "))
            {
                instrumen = slot.label.upToFirstOccurrenceOf(" - ", false, false);
                teknik = slot.label.fromFirstOccurrenceOf(" - ", false, false);
            }
            SamplingSessionRow row;
            row.no = juce::String(samplingSession.rows.size() + 1);
            row.instrumen = instrumen;
            row.laras = info.usesLarasScale ? (bank->laras == Laras::Slendro ? "Slendro" : "Pelog") : "Non-Laras";
            row.teknikArtikulasi = teknik;
            row.wavPath = firstPath;
            samplingSession.rows.push_back(std::move(row));
        }
        commitPadEdit(std::move(snap));
        return multi ? "Satu tuts hanya satu bunyi; hanya berkas pertama yang dipakai." : "";
    }

    // Tuts kosong: buat pad baru pada nada ini dengan SATU bunyi (berkas pertama).
    auto snap = captureSnapshot();
    const auto info = InstrumentModel::getInfo(bank->instrument);
    PadContext context;
    {
        const juce::ScopedLock lock(bankLock);
        context = { bank->instrument, bank->laras, info.usesLarasScale, lainnyaAlat };
    }
    SamplingSessionRow row;
    row.no = juce::String(samplingSession.rows.size() + 1);
    row.instrumen = rowInstrumentName(context);
    row.laras = info.usesLarasScale ? (bank->laras == Laras::Slendro ? "Slendro" : "Pelog") : "Non-Laras";
    row.teknikArtikulasi = SampleBankLoader::customMidiKeyId(midiNote);
    row.keterangan = "Nada MIDI " + juce::MidiMessage::getMidiNoteName(midiNote, true, true, 3);
    row.wavPath = firstPath;
    samplingSession.rows.push_back(std::move(row));
    commitPadEdit(std::move(snap));
    return multi ? "Satu tuts hanya satu bunyi; hanya berkas pertama yang dipakai." : "";
}

juce::String VLTSadalarasAudioProcessor::moveRecordings(int fromMidiNote, int toMidiNote)
{
    auto bank = getActiveBankSnapshot();
    if (bank == nullptr || !PianoKeyboardGeometry::isValidNote(fromMidiNote)
        || !PianoKeyboardGeometry::isValidNote(toMidiNote))
        return "Nada piano tidak valid.";

    const auto fromIt = bank->midiToSlotIndex.find(fromMidiNote);
    if (fromIt == bank->midiToSlotIndex.end())
        return "Pad asal tidak ditemukan.";
    const auto& fromSlot = bank->slots[static_cast<size_t>(fromIt->second)];
    if (fromSlot.variations.empty())
        return "Pad asal tidak memiliki rekaman.";

    const auto info = InstrumentModel::getInfo(bank->instrument);
    PadContext ctx;
    {
        const juce::ScopedLock lock(bankLock);
        ctx = { bank->instrument, bank->laras, info.usesLarasScale, lainnyaAlat };
    }

    // Teknik/baris tujuan: pad nada tujuan bila ada, kalau tidak dibuat lewat kunci midi_<nada>.
    const auto toIt = bank->midiToSlotIndex.find(toMidiNote);
    const SampleSlot* toSlot = toIt != bank->midiToSlotIndex.end()
                                   ? &bank->slots[static_cast<size_t>(toIt->second)] : nullptr;
    const juce::String toTeknik = toSlot != nullptr
        ? ((info.usesLarasScale && toSlot->octave > 0) ? toSlot->keyId : toSlot->label)
        : SampleBankLoader::customMidiKeyId(toMidiNote);

    auto snap = captureSnapshot();

    // Pad yang diisi dari folder Samples (bukan sesi) belum punya baris: buatkan
    // baris dari variasi yang ada supaya seluruh variasi ikut pindah/ditukar utuh.
    auto materializeVariations = [&](const SampleSlot& slot)
    {
        bool owned = false;
        for (const auto& row : samplingSession.rows)
            if (rowBelongsToSlot(row, ctx, slot)) { owned = true; break; }
        if (owned || slot.variations.empty())
            return;
        const juce::String teknik = (info.usesLarasScale && slot.octave > 0) ? slot.keyId : slot.label;
        const bool isCustomNote = SampleBankLoader::midiNoteFromCustomKeyId(slot.keyId) >= 0;
        for (const auto& v : slot.variations)
        {
            if (v == nullptr)
                continue;
            SamplingSessionRow row;
            row.no = juce::String(samplingSession.rows.size() + 1);
            row.instrumen = rowInstrumentName(ctx);
            row.laras = info.usesLarasScale ? (bank->laras == Laras::Slendro ? "Slendro" : "Pelog") : "Non-Laras";
            row.teknikArtikulasi = isCustomNote ? slot.keyId : teknik;
            row.wavPath = v->sourceFile.getFullPathName();
            samplingSession.rows.push_back(std::move(row));
        }
    };
    materializeVariations(fromSlot);
    if (toSlot != nullptr)
        materializeVariations(*toSlot);

    // Kumpulkan seluruh baris milik pad asal dan pad tujuan SETELAH materialisasi,
    // supaya pointer tidak valid karena realokasi vector.
    std::vector<SamplingSessionRow*> fromRows, toRows;
    for (auto& row : samplingSession.rows)
    {
        if (rowBelongsToSlot(row, ctx, fromSlot))
            fromRows.push_back(&row);
        if (toSlot != nullptr && rowBelongsToSlot(row, ctx, *toSlot))
            toRows.push_back(&row);
    }
    if (fromRows.empty())
        return "Tidak ada rekaman yang bisa digeser.";

    if (toSlot != nullptr && !toRows.empty())
    {
        // Tukar utuh: tuts tujuan menerima SELURUH variasi pad asal, tuts asal
        // menerima seluruh variasi pad tujuan. Tidak ada variasi yang hilang.
        juce::StringArray fromWav, toWav;
        for (auto* r : fromRows)
            if (r->wavPath.trim().isNotEmpty()) fromWav.add(r->wavPath);
        for (auto* r : toRows)
            if (r->wavPath.trim().isNotEmpty()) toWav.add(r->wavPath);
        size_t fi = 0, ti = 0;
        for (auto* r : toRows)
            r->wavPath = fi < fromWav.size() ? fromWav[fi++] : juce::String();
        for (auto* r : fromRows)
            r->wavPath = ti < toWav.size() ? toWav[ti++] : juce::String();
        commitPadEdit(std::move(snap));
        return {};
    }

    // Tuts kosong (tanpa pad terdaftar): seluruh baris asal retarget ke kunci nada
    // tujuan, semua variasi ikut pindah, tuts asal menjadi kosong.
    for (auto* r : fromRows)
    {
        r->teknikArtikulasi = toTeknik;
        r->keterangan = "Nada MIDI " + juce::MidiMessage::getMidiNoteName(toMidiNote, true, true, 3);
    }
    commitPadEdit(std::move(snap));
    return {};
}

juce::String VLTSadalarasAudioProcessor::addRecordingsAsNewPads(const juce::Array<juce::File>& files)
{
    auto snap = captureSnapshot();
    auto bank = getActiveBankSnapshot();
    if (bank == nullptr)
        return "Instrumen belum siap.";

    const auto info = InstrumentModel::getInfo(bank->instrument);
    PadContext c;
    {
        const juce::ScopedLock lock(bankLock);
        c = { bank->instrument, bank->laras, info.usesLarasScale, lainnyaAlat };
    }

    int added = 0;
    bool anyAudio = false;
    for (const auto& f : files)
        anyAudio = anyAudio || isAudioFile(f);
    if (anyAudio)
        materializePlaceholders(samplingSession, c, *bank);
    for (const auto& f : files)
    {
        if (!isAudioFile(f))
            continue;
        SamplingSessionRow row;
        row.no = juce::String(samplingSession.rows.size() + 1);
        row.instrumen = rowInstrumentName(c);
        row.laras = c.usesLaras ? (c.laras == Laras::Slendro ? "Slendro" : "Pelog") : "Non-Laras";
        row.teknikArtikulasi = f.getFileNameWithoutExtension().replaceCharacter('_', ' ');
        row.wavPath = f.getFullPathName();
        if (!samplingSession.rows.empty())
        {
            row.mic = samplingSession.rows.back().mic;
            row.player = samplingSession.rows.back().player;
        }
        samplingSession.rows.push_back(std::move(row));
        ++added;
    }
    if (added == 0)
        return "Tidak ada berkas suara (.wav, .aif, .aiff, .flac) yang bisa ditambahkan.";
    commitPadEdit(std::move(snap));
    return {};
}

juce::String VLTSadalarasAudioProcessor::removeVariationFromSlot(int slotIndex, int variationIndex)
{
    auto snap = captureSnapshot();
    auto bank = getActiveBankSnapshot();
    if (bank == nullptr || slotIndex < 0 || slotIndex >= static_cast<int>(bank->slots.size()))
        return "Pad tidak ditemukan.";

    const auto& slot = bank->slots[static_cast<size_t>(slotIndex)];
    if (variationIndex < 0 || variationIndex >= static_cast<int>(slot.variations.size()))
        return "Variasi rekaman tidak ditemukan.";

    const auto& var = slot.variations[static_cast<size_t>(variationIndex)];
    if (var == nullptr)
        return "Variasi rekaman tidak ditemukan.";

    const auto info = InstrumentModel::getInfo(bank->instrument);
    PadContext ctx;
    {
        const juce::ScopedLock lock(bankLock);
        ctx = { bank->instrument, bank->laras, info.usesLarasScale, lainnyaAlat };
    }

    // Variasi dari folder Samples (sessionRowIndex < 0): sembunyikan berkasnya dari bank
    // (berkas aslinya tetap utuh di folder) lalu muat ulang. Baris sesi tidak tersentuh.
    if (var->sessionRowIndex < 0
        || static_cast<size_t>(var->sessionRowIndex) >= samplingSession.rows.size())
    {
        hideSampleFile(var->sourceFile);
        return {};
    }

    int matchingRowsForSlot = 0;
    for (const auto& r : samplingSession.rows)
        if (rowBelongsToSlot(r, ctx, slot))
            ++matchingRowsForSlot;

    const size_t targetIdx = static_cast<size_t>(var->sessionRowIndex);
    if (matchingRowsForSlot <= 1)
    {
        // Pertahankan baris beserta metadata arsip (deskripsi, mikrofon, pemain); kosongkan tautan audionya saja.
        samplingSession.rows[targetIdx].wavPath.clear();
    }
    else
    {
        samplingSession.rows.erase(samplingSession.rows.begin() + static_cast<std::ptrdiff_t>(targetIdx));
    }

    commitPadEdit(std::move(snap));
    return {};
}

juce::String VLTSadalarasAudioProcessor::replaceVariationInSlot(int slotIndex, int variationIndex, const juce::File& newAudioFile)
{
    auto snap = captureSnapshot();
    auto bank = getActiveBankSnapshot();
    if (bank == nullptr || slotIndex < 0 || slotIndex >= static_cast<int>(bank->slots.size()))
        return "Pad tidak ditemukan.";
    if (!SampleBankLoader::isSupportedAudioFile(newAudioFile))
        return "Format berkas tidak didukung. Pilih berkas .wav, .aif, .aiff, atau .flac.";

    const auto& slot = bank->slots[static_cast<size_t>(slotIndex)];
    if (variationIndex < 0 || variationIndex >= static_cast<int>(slot.variations.size()))
        return "Variasi rekaman tidak ditemukan.";

    const auto& var = slot.variations[static_cast<size_t>(variationIndex)];
    if (var != nullptr && var->sessionRowIndex >= 0
        && static_cast<size_t>(var->sessionRowIndex) < samplingSession.rows.size())
    {
        samplingSession.rows[static_cast<size_t>(var->sessionRowIndex)].wavPath = newAudioFile.getFullPathName();
        commitPadEdit(std::move(snap));
        return {};
    }

    // Jika variasi lama berasal dari folder Samples, tambahkan berkas pengganti ke pad ini melalui sesi.
    return addRecordingsToSlot(slotIndex, juce::Array<juce::File> { newAudioFile });
}

juce::String VLTSadalarasAudioProcessor::saveDemoMidiWithTempoMap(const juce::File& targetFile) const
{
    if (targetFile == juce::File())
        return "Lokasi tujuan ekspor tidak valid.";
    const double bpm = juce::jmax(20.0, getEffectiveTempoBpm());
    if (!demoPlayer.saveMidiFileWithTempo(targetFile, bpm))
        return "Gagal menyimpan pola Demo MIDI ke " + targetFile.getFileName();
    return {};
}

juce::String VLTSadalarasAudioProcessor::exportRecordingFile(const juce::File& sourceFile, const juce::File& targetFile) const
{
    if (!sourceFile.existsAsFile())
        return "Berkas rekaman sumber tidak ditemukan.";
    if (targetFile == juce::File())
        return "Lokasi tujuan ekspor tidak valid.";

    targetFile.getParentDirectory().createDirectory();
    if (sourceFile == targetFile)
        return {};

    // Ekspor WAV: tulis ulang dengan chunk tempo (ACID) agar DAW tahu BPM rekaman.
    if (targetFile.hasFileExtension("wav"))
    {
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(sourceFile));
        if (reader != nullptr && reader->lengthInSamples > 0 && reader->sampleRate > 0.0)
        {
            double bpm = SampleBankLoader::detectTempoBpmFromFileName(sourceFile.getFileNameWithoutExtension());
            if (bpm <= 0.0)
                bpm = juce::jmax(20.0, getEffectiveTempoBpm());
            const double durationSec = static_cast<double>(reader->lengthInSamples) / reader->sampleRate;
            juce::StringPairArray metadata;
            metadata.set("MetaDataSource", "WAV");
            metadata.set(juce::WavAudioFormat::acidTempo, juce::String(bpm, 3));
            metadata.set(juce::WavAudioFormat::acidStretch, "1");
            metadata.set(juce::WavAudioFormat::acidOneShot, "0");
            metadata.set(juce::WavAudioFormat::acidBeats, juce::String(juce::jmax(1, juce::roundToInt(durationSec * bpm / 60.0))));
            metadata.set(juce::WavAudioFormat::acidDenominator, "4");
            metadata.set(juce::WavAudioFormat::acidNumerator, "4");

            const int bits = reader->bitsPerSample > 0 ? static_cast<int>(reader->bitsPerSample) : 24;
            auto out = std::make_unique<juce::FileOutputStream>(targetFile);
            if (out->openedOk())
            {
                out->setPosition(0);
                out->truncate();
                juce::WavAudioFormat wav;
                std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(
                    out.get(), reader->sampleRate,
                    static_cast<unsigned int>(juce::jlimit(1, 2, static_cast<int>(reader->numChannels))),
                    bits, metadata, 0));
                if (writer != nullptr)
                {
                    out.release(); // writer memiliki stream
                    juce::AudioBuffer<float> tmp(static_cast<int>(reader->numChannels), 16384);
                    juce::int64 pos = 0;
                    while (pos < reader->lengthInSamples)
                    {
                        const int n = static_cast<int>(juce::jmin<juce::int64>(16384, reader->lengthInSamples - pos));
                        reader->read(&tmp, 0, n, pos, true, reader->numChannels > 1);
                        if (!writer->writeFromAudioSampleBuffer(tmp, 0, n))
                            break;
                        pos += n;
                    }
                    return {};
                }
            }
        }
        // Jika gagal menulis ulang, jatuh ke salin biasa di bawah.
    }

    if (!sourceFile.copyFileTo(targetFile))
        return "Gagal mengekspor berkas rekaman ke " + targetFile.getFullPathName();
    return {};
}

juce::String VLTSadalarasAudioProcessor::exportActiveInstrumentArchive(const juce::File& packageFile)
{
    auto bank = getActiveBankSnapshot();
    if (bank == nullptr)
        return "Instrumen belum siap.";

    if (bank->instrument == InstrumentId::Lainnya && getLainnyaAlat().isNotEmpty())
        return exportAlatPackage(packageFile);

    const auto& info = InstrumentModel::getInfo(bank->instrument);
    const juce::String instTitle = (bank->instrument == InstrumentId::Lainnya && getLainnyaAlat().isNotEmpty())
                                       ? getLainnyaAlat()
                                       : juce::String(info.displayName);

    SamplingSession pkg;
    pkg.sessionTitle = "ARSIP REKAMAN: " + instTitle;
    juce::ZipFile::Builder builder;
    std::map<juce::String, juce::String> stored;
    int counter = 0;

    for (const auto& slot : bank->slots)
    {
        for (const auto& var : slot.variations)
        {
            if (var == nullptr || !var->sourceFile.existsAsFile())
                continue;

            SamplingSessionRow r;
            if (var->sessionRowIndex >= 0 && static_cast<size_t>(var->sessionRowIndex) < samplingSession.rows.size())
            {
                r = samplingSession.rows[static_cast<size_t>(var->sessionRowIndex)];
            }
            else
            {
                r.instrumen = instTitle.toUpperCase();
                r.laras = info.usesLarasScale ? (bank->laras == Laras::Slendro ? "Slendro" : "Pelog") : "Non-Laras";
                r.teknikArtikulasi = info.usesLarasScale && slot.octave > 0 ? slot.keyId : slot.label;
            }
            r.no = juce::String(pkg.rows.size() + 1);

            auto it = stored.find(var->sourceFile.getFullPathName());
            if (it == stored.end())
            {
                const juce::String inside = "rekaman/" + juce::String(++counter) + "_" + var->sourceFile.getFileName();
                builder.addFile(var->sourceFile, 5, inside);
                it = stored.emplace(var->sourceFile.getFullPathName(), inside).first;
            }
            r.wavPath = it->second;
            pkg.rows.push_back(std::move(r));
        }
    }

    if (pkg.rows.empty())
        return "Belum ada rekaman audio pada instrumen " + instTitle + " untuk diekspor.";

    juce::TemporaryFile csvTmp(juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("vlt_arsip.csv"));
    juce::String err;
    if (!SessionTemplateIO::saveToCsv(csvTmp.getFile(), pkg, err))
        return err;
    juce::MemoryBlock csvData;
    csvTmp.getFile().loadFileAsData(csvData);
    builder.addEntry(new juce::MemoryInputStream(csvData, true), 6, "alat.csv", juce::Time::getCurrentTime());

    const auto photo = getActiveInstrumentImageFile();
    if (photo.existsAsFile())
        builder.addFile(photo, 6, "foto" + photo.getFileExtension().toLowerCase());

    packageFile.getParentDirectory().createDirectory();
    juce::TemporaryFile out(packageFile);
    {
        juce::FileOutputStream os(out.getFile());
        if (!os.openedOk() || !builder.writeToStream(os, nullptr))
            return "Gagal menulis arsip rekaman ke " + packageFile.getFullPathName();
    }
    if (!out.overwriteTargetFileWithTemporary())
        return "Gagal menyimpan arsip rekaman ke " + packageFile.getFullPathName();
    return {};
}

juce::String VLTSadalarasAudioProcessor::renameSlot(int slotIndex, const juce::String& newNameRaw)
{
    auto snap = captureSnapshot();
    auto bank = getActiveBankSnapshot();
    if (bank == nullptr || slotIndex < 0 || slotIndex >= static_cast<int>(bank->slots.size()))
        return "Pad tidak ditemukan.";
    const juce::String newName = newNameRaw.trim();
    if (newName.isEmpty())
        return "Nama pad tidak boleh kosong.";

    const auto info = InstrumentModel::getInfo(bank->instrument);
    const auto& slot = bank->slots[static_cast<size_t>(slotIndex)];
    if (info.usesLarasScale && slot.octave > 0)
        return "Pad nada (angka laras) memakai nama tetap dan tidak bisa diganti namanya.";

    PadContext c;
    {
        const juce::ScopedLock lock(bankLock);
        c = { bank->instrument, bank->laras, info.usesLarasScale, lainnyaAlat };
    }

    materializePlaceholders(samplingSession, c, *bank);
    std::vector<size_t> owned;
    for (size_t i = 0; i < samplingSession.rows.size(); ++i)
        if (rowBelongsToSlot(samplingSession.rows[i], c, slot))
            owned.push_back(i);
    if (owned.empty())
        return "Pad ini berasal dari folder Samples atau pad bawaan, jadi namanya tidak bisa diganti dari sini. "
               "Seret rekaman ke pad ini atau buat pad baru.";

    const juce::String prefix = (c.inst == InstrumentId::Lainnya && c.alat.isEmpty())
                                    ? samplingSession.rows[owned.front()].instrumen.trim() + " - " : juce::String();
    const juce::String newKey = (prefix + newName).toLowerCase().replaceCharacter(' ', '_');
    for (size_t i = 0; i < bank->slots.size(); ++i)
        if (static_cast<int>(i) != slotIndex && bank->slots[i].keyId == newKey)
            return "Sudah ada pad lain bernama \"" + newName + "\".";

    for (auto i : owned)
        samplingSession.rows[i].teknikArtikulasi = newName;
    {
        const juce::ScopedLock lock(bankLock);
        auto& order = padOrder[static_cast<int>(c.inst)];
        const int pos = order.indexOf(slot.keyId);
        if (pos >= 0)
            order.set(pos, newKey);
    }
    commitPadEdit(std::move(snap));
    return {};
}

juce::String VLTSadalarasAudioProcessor::deleteSlot(int slotIndex)
{
    auto snap = captureSnapshot();
    auto bank = getActiveBankSnapshot();
    if (bank == nullptr || slotIndex < 0 || slotIndex >= static_cast<int>(bank->slots.size()))
        return "Pad tidak ditemukan.";

    const auto info = InstrumentModel::getInfo(bank->instrument);
    const auto& slot = bank->slots[static_cast<size_t>(slotIndex)];
    PadContext c;
    {
        const juce::ScopedLock lock(bankLock);
        c = { bank->instrument, bank->laras, info.usesLarasScale, lainnyaAlat };
    }

    materializePlaceholders(samplingSession, c, *bank);

    // Pad dari folder Samples belum punya baris sesi: materialisasi dulu dari variasinya,
    // supaya seluruh isi pad (termasuk berkas Samples) bisa dihapus dari dalam app.
    juce::Array<juce::File> sampleFiles;
    bool owned = false;
    for (const auto& r : samplingSession.rows)
        if (rowBelongsToSlot(r, c, slot)) { owned = true; break; }
    if (!owned && !slot.variations.empty())
    {
        const juce::String teknik = (info.usesLarasScale && slot.octave > 0) ? slot.keyId : slot.label;
        const bool isCustomNote = SampleBankLoader::midiNoteFromCustomKeyId(slot.keyId) >= 0;
        for (const auto& v : slot.variations)
        {
            if (v == nullptr)
                continue;
            SamplingSessionRow row;
            row.no = juce::String(samplingSession.rows.size() + 1);
            row.instrumen = rowInstrumentName(c);
            row.laras = info.usesLarasScale ? (bank->laras == Laras::Slendro ? "Slendro" : "Pelog") : "Non-Laras";
            row.teknikArtikulasi = isCustomNote ? slot.keyId : teknik;
            row.wavPath = v->sourceFile.getFullPathName();
            samplingSession.rows.push_back(std::move(row));
        }
    }
    for (const auto& v : slot.variations)
        if (v != nullptr && v->sessionRowIndex < 0)
            sampleFiles.add(v->sourceFile);

    const auto before = samplingSession.rows.size();
    samplingSession.rows.erase(std::remove_if(samplingSession.rows.begin(), samplingSession.rows.end(),
                                              [&](const SamplingSessionRow& r) { return rowBelongsToSlot(r, c, slot); }),
                               samplingSession.rows.end());
    if (samplingSession.rows.size() == before && sampleFiles.isEmpty())
        return "Pad ini tidak memiliki rekaman yang bisa dihapus.";

    {
        const juce::ScopedLock lock(bankLock);
        padOrder[static_cast<int>(c.inst)].removeString(slot.keyId);
    }
    commitPadEdit(std::move(snap));
    if (!sampleFiles.isEmpty())
        hideSampleFiles(sampleFiles);   // berkas Samples tidak dimuat ulang; berkas aslinya tetap utuh
    return {};
}

juce::String VLTSadalarasAudioProcessor::exportAlatPackage(const juce::File& packageFile)
{
    const juce::String alat = getLainnyaAlat();
    if (alat.isEmpty())
        return "Pilih satu alat tambahan dulu.";

    SamplingSession pkg;
    pkg.sessionTitle = "PAKET ALAT: " + alat;

    // --- Manifest v2: identitas alat untuk pengembang/perekam lain ---
    AlatPackageSpec spec = AlatPackageSpec::fromAlatName(alat);
    {
        // Kategori & laras diambil dari baris pertama alat ini bila ada.
        const auto first = std::find_if(samplingSession.rows.begin(), samplingSession.rows.end(),
                                         [&](const SamplingSessionRow& r) {
                                             return r.instrumen.trim().equalsIgnoreCase(alat);
                                         });
        if (first != samplingSession.rows.end())
        {
            const juce::String laras = first->laras.trim();
            spec.laras = laras.isEmpty() ? "Non-Laras" : laras;
        }
        spec.category = "Alat Tambahan";
        // Kredit perekam: mic/player dari baris yang memilikinya.
        for (const auto& r : samplingSession.rows)
            if (r.instrumen.trim().equalsIgnoreCase(alat))
            {
                if (spec.recorder.isEmpty() && r.player.trim().isNotEmpty() && r.player.trim() != "-")
                    spec.recorder = r.player.trim();
            }
    }
    // Daftar pad unik dari baris sesi.
    for (const auto& r : samplingSession.rows)
        if (r.instrumen.trim().equalsIgnoreCase(alat))
            spec.padNames.addIfNotAlreadyThere(r.teknikArtikulasi.trim().isEmpty() ? "Pad 1" : r.teknikArtikulasi.trim(), true);

    auto root = std::make_unique<juce::XmlElement>("VltAlatPackage");
    spec.writeToXml(*root);

    juce::ZipFile::Builder builder;
    std::map<juce::String, juce::File> nameIndex;
    bool indexBuilt = false;
    std::map<juce::String, juce::String> stored;   // berkas asli -> nama di dalam paket
    int counter = 0, missing = 0;

    for (const auto& src : samplingSession.rows)
    {
        if (!src.instrumen.trim().equalsIgnoreCase(alat))
            continue;
        SamplingSessionRow r = src;
        if (r.wavPath.trim().isNotEmpty())
        {
            const auto f = SampleBankLoader::resolveWavPath(r.wavPath, getLibraryRoot(), &samplingSession, nameIndex, indexBuilt);
            if (f.existsAsFile())
            {
                auto it = stored.find(f.getFullPathName());
                if (it == stored.end())
                {
                    const juce::String inside = "rekaman/" + juce::String(++counter) + "_" + f.getFileName();
                    builder.addFile(f, 5, inside);
                    it = stored.emplace(f.getFullPathName(), inside).first;
                }
                r.wavPath = it->second;
            }
            else
            {
                r.wavPath = {};
                ++missing;
            }
        }
        pkg.rows.push_back(std::move(r));
    }
    if (pkg.rows.empty())
        return "Alat ini belum punya pad.";

    // --- manifest.xml (WAJIB, format v2) ---
    {
        juce::MemoryOutputStream manifestStream;
        root->writeTo(manifestStream);
        builder.addEntry(new juce::MemoryInputStream(manifestStream.getData(), manifestStream.getDataSize(), true),
                         6, "manifest.xml", juce::Time::getCurrentTime());
    }

    // --- alat.csv (WAJIB, kompatibilitas v1) ---
    juce::TemporaryFile csvTmp(juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("vlt_alat.csv"));
    juce::String err;
    if (!SessionTemplateIO::saveToCsv(csvTmp.getFile(), pkg, err))
        return err;
    juce::MemoryBlock csvData;
    csvTmp.getFile().loadFileAsData(csvData);
    builder.addEntry(new juce::MemoryInputStream(csvData, true), 6, "alat.csv", juce::Time::getCurrentTime());

    // --- foto (opsional) ---
    const auto photo = getAlatImageFile(alat);
    if (photo.existsAsFile())
        builder.addFile(photo, 6, "foto" + photo.getFileExtension().toLowerCase());

    packageFile.getParentDirectory().createDirectory();
    juce::TemporaryFile out(packageFile);
    {
        juce::FileOutputStream os(out.getFile());
        if (!os.openedOk() || !builder.writeToStream(os, nullptr))
            return "Gagal menulis paket ke " + packageFile.getFullPathName();
    }
    if (!out.overwriteTargetFileWithTemporary())
        return "Gagal menyimpan paket ke " + packageFile.getFullPathName();
    return missing > 0 ? juce::String(missing) + " rekaman tidak ditemukan dan tidak ikut dalam paket." : juce::String();
}

juce::String VLTSadalarasAudioProcessor::importAlatPackage(const juce::File& packageFile)
{
    juce::ZipFile zip(packageFile);
    const int csvIndex = zip.getIndexOfFileName("alat.csv");
    const int manifestIndex = zip.getIndexOfFileName("manifest.xml");
    if (zip.getNumEntries() == 0 || (csvIndex < 0 && manifestIndex < 0))
        return "Berkas ini bukan paket alat VLT Sadalaras.";

    // --- Manifest v2 (opsional): identitas alat yang lebih kaya dari nama di CSV ---
    AlatPackageSpec spec;
    if (manifestIndex >= 0)
    {
        std::unique_ptr<juce::InputStream> in(zip.createStreamForEntry(manifestIndex));
        if (in == nullptr)
            return "Manifest paket tidak bisa dibaca.";
        {
            const juce::String xmlText = in->readEntireStreamAsString();
            if (auto root = juce::XmlDocument::parse(xmlText))
            {
                juce::String manifestErr;
                if (!AlatPackageSpec::readFromXml(*root, spec, manifestErr))
                    return manifestErr;
            }
            else
            {
                return "Manifest paket tidak bisa dibaca sebagai XML.";
            }
        }
    }

    auto snap = captureSnapshot();

    SamplingSession pkg;
    if (csvIndex >= 0)
    {
        juce::TemporaryFile csvTmp(juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("vlt_impor.csv"));
        std::unique_ptr<juce::InputStream> in(zip.createStreamForEntry(csvIndex));
        juce::FileOutputStream os(csvTmp.getFile());
        if (in == nullptr || !os.openedOk())
            return "Paket tidak bisa dibaca.";
        os.writeFromInputStream(*in, -1);
        os.flush();
        juce::String err;
        if (!SessionTemplateIO::loadFromCsv(csvTmp.getFile(), pkg, err))
            return "Isi paket rusak: " + err;
    }
    else
    {
        // Paket v2 tanpa CSV: bangun baris sesi dari daftar pad di manifest.
        pkg.sessionTitle = "PAKET ALAT: " + spec.name;
        int n = 1;
        for (const auto& pad : spec.padNames)
        {
            SamplingSessionRow row;
            row.no = juce::String(n++);
            row.instrumen = spec.name;
            row.laras = spec.laras.isEmpty() ? "Non-Laras" : spec.laras;
            row.teknikArtikulasi = pad;
            if (spec.recorder.isNotEmpty())
                row.player = spec.recorder;
            pkg.rows.push_back(std::move(row));
        }
        if (pkg.rows.empty())
            return "Paket kosong atau terlalu besar.";
    }
    if (pkg.rows.empty() || pkg.rows.size() > 500)
        return "Paket kosong atau terlalu besar.";

    // Nama alat: manifest menang atas nama di CSV; fallback ke baris pertama CSV.
    juce::String baseName = spec.name.isNotEmpty() ? spec.name : pkg.rows.front().instrumen.trim();
    if (baseName.isEmpty() || baseName.equalsIgnoreCase("demo") || baseName.equalsIgnoreCase("lainnya"))
        return "Nama alat di dalam paket tidak valid.";
    for (int i = 0; i < static_cast<int>(InstrumentId::Lainnya); ++i)
        if (InstrumentModel::sessionNameMatchesInstrument(static_cast<InstrumentId>(i), baseName))
            return "Nama alat di paket (\"" + baseName + "\") sama dengan instrumen bawaan.";

    juce::String name = baseName;
    const auto existing = getLainnyaAlatNames();
    for (int n = 2; existing.contains(name, true); ++n)
        name = baseName + " (" + juce::String(n) + ")";

    // Ekstrak hanya berkas dengan nama aman ke folder milik alat ini (tidak mengikuti jalur di dalam zip).
    const auto dir = getUserAlatDirectory().getChildFile("paket").getChildFile(slugOf(name));
    dir.createDirectory();
    juce::File photo;
    for (int i = 0; i < zip.getNumEntries(); ++i)
    {
        const auto* entry = zip.getEntry(i);
        if (entry == nullptr || i == csvIndex || i == manifestIndex || entry->filename.endsWithChar('/'))
            continue;
        const auto leaf = juce::File::createLegalFileName(juce::File(entry->filename).getFileName());
        if (leaf.isEmpty())
            continue;
        std::unique_ptr<juce::InputStream> in(zip.createStreamForEntry(i));
        juce::FileOutputStream os(dir.getChildFile(leaf));
        if (in == nullptr || !os.openedOk())
            return "Gagal mengekstrak " + leaf;
        os.setPosition(0);
        os.truncate();
        os.writeFromInputStream(*in, -1);
        os.flush();
        if (leaf.startsWithIgnoreCase("foto."))
            photo = dir.getChildFile(leaf);
    }
    if (photo.existsAsFile())
    {
        getUserAlatDirectory().createDirectory();
        photo.copyFileTo(getUserAlatDirectory().getChildFile(slugOf(name) + photo.getFileExtension().toLowerCase()));
    }

    for (auto r : pkg.rows)
    {
        r.instrumen = name;
        r.no = juce::String(samplingSession.rows.size() + 1);
        if (r.wavPath.trim().isNotEmpty())
            r.wavPath = dir.getChildFile(juce::File::createLegalFileName(juce::File(r.wavPath).getFileName())).getFullPathName();
        samplingSession.rows.push_back(std::move(r));
    }
    {
        const juce::ScopedLock lock(bankLock);
        lainnyaAlat = name;
    }
    if (auto* prm = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter("instrument")))
        *prm = static_cast<int>(InstrumentId::Lainnya);
    commitPadEdit(std::move(snap));
    return {};
}

juce::String VLTSadalarasAudioProcessor::addAlat(const juce::String& alatNameRaw, const juce::StringArray& padNamesRaw,
                                                 const juce::File& image)
{
    auto snap = captureSnapshot();
    const juce::String name = alatNameRaw.trim();
    if (name.isEmpty())
        return "Nama alat tidak boleh kosong.";
    if (name.equalsIgnoreCase("demo") || name.equalsIgnoreCase("lainnya"))
        return "Nama itu dipakai sistem. Pilih nama lain.";
    for (int i = 0; i < static_cast<int>(InstrumentId::Lainnya); ++i)
        if (InstrumentModel::sessionNameMatchesInstrument(static_cast<InstrumentId>(i), name))
            return "\"" + name + "\" dikenali sebagai " + InstrumentModel::getAllInstruments()[static_cast<size_t>(i)].displayName
                   + ". Tambahkan pad atau rekamannya langsung ke instrumen itu, atau pakai nama lain.";
    if (getLainnyaAlatNames().contains(name, true))
        return "Alat \"" + name + "\" sudah ada.";

    juce::StringArray pads;
    for (const auto& p : padNamesRaw)
        if (p.trim().isNotEmpty())
            pads.addIfNotAlreadyThere(p.trim(), true);
    if (pads.isEmpty())
        pads.add("Pad 1");

    if (image.existsAsFile())
    {
        const auto dir = getUserAlatDirectory();
        dir.createDirectory();
        const auto dest = dir.getChildFile(slugOf(name) + image.getFileExtension().toLowerCase());
        if (!image.copyFileTo(dest))
            return "Foto alat gagal disalin ke " + dest.getFullPathName();
    }

    for (const auto& pad : pads)
    {
        SamplingSessionRow row;
        row.no = juce::String(samplingSession.rows.size() + 1);
        row.instrumen = name;
        row.laras = "Non-Laras";
        row.teknikArtikulasi = pad;
        if (!samplingSession.rows.empty())
        {
            row.mic = samplingSession.rows.back().mic;
            row.player = samplingSession.rows.back().player;
        }
        samplingSession.rows.push_back(std::move(row));
    }
    {
        const juce::ScopedLock lock(bankLock);
        lainnyaAlat = name;
    }
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter("instrument")))
        *p = static_cast<int>(InstrumentId::Lainnya);
    commitPadEdit(std::move(snap));
    return {};
}

juce::String VLTSadalarasAudioProcessor::renameAlat(const juce::String& newNameRaw)
{
    auto snap = captureSnapshot();
    const juce::String oldName = getLainnyaAlat();
    const juce::String name = newNameRaw.trim();
    if (oldName.isEmpty())
        return "Pilih satu alat tambahan dulu.";
    if (name.isEmpty())
        return "Nama alat tidak boleh kosong.";
    if (name.equalsIgnoreCase("demo") || name.equalsIgnoreCase("lainnya"))
        return "Nama itu dipakai sistem. Pilih nama lain.";
    for (int i = 0; i < static_cast<int>(InstrumentId::Lainnya); ++i)
        if (InstrumentModel::sessionNameMatchesInstrument(static_cast<InstrumentId>(i), name))
            return "\"" + name + "\" dikenali sebagai instrumen bawaan. Pakai nama lain.";
    if (!name.equalsIgnoreCase(oldName) && getLainnyaAlatNames().contains(name, true))
        return "Alat \"" + name + "\" sudah ada.";

    for (auto& r : samplingSession.rows)
        if (r.instrumen.trim().equalsIgnoreCase(oldName))
            r.instrumen = name;
    const auto oldImg = getAlatImageFile(oldName);
    if (oldImg.existsAsFile())
        oldImg.copyFileTo(getUserAlatDirectory().getChildFile(slugOf(name) + oldImg.getFileExtension()));
    {
        const juce::ScopedLock lock(bankLock);
        lainnyaAlat = name;
    }
    commitPadEdit(std::move(snap));
    return {};
}

juce::String VLTSadalarasAudioProcessor::deleteAlat()
{
    auto snap = captureSnapshot();
    const juce::String name = getLainnyaAlat();
    if (name.isEmpty())
        return "Pilih satu alat tambahan dulu.";
    samplingSession.rows.erase(std::remove_if(samplingSession.rows.begin(), samplingSession.rows.end(),
                                              [&](const SamplingSessionRow& r) { return r.instrumen.trim().equalsIgnoreCase(name); }),
                               samplingSession.rows.end());
    {
        const juce::ScopedLock lock(bankLock);
        lainnyaAlat = {};
    }
    commitPadEdit(std::move(snap));
    return {};
}

juce::File VLTSadalarasAudioProcessor::detectDefaultLibraryRoot()
{
    const juce::File exeFile = juce::File::getSpecialLocation(juce::File::currentExecutableFile);

   #if JUCE_MAC
    // 1. Resources di dalam bundle modul ini (aplikasi .app, VST3, atau AU).
    //    Paket DMG menanamkan Samples/Assets/Presets/Sessions di sini sehingga
    //    plugin langsung siap pakai di DAW.
    const juce::File bundleResources = getBundleResourcesFromModulePath();
    if (isUsableLibraryRoot(bundleResources))
        return bundleResources;

    // 2. Lokasi pustaka pengguna yang dipasang Install_Plugins_macOS.command
    const juce::File macDocsLib = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                                      .getChildFile("VLT Sadalaras");
    if (isUsableLibraryRoot(macDocsLib))
        return macDocsLib;

    // 3. Cadangan di Application Support (lebih ramah untuk host DAW tersandbox)
    const juce::File macAppSupportLib = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                                            .getChildFile("Application Support")
                                            .getChildFile("VLT Sadalaras");
    if (isUsableLibraryRoot(macAppSupportLib))
        return macAppSupportLib;
   #endif

    // Search upward from executable/plugin location for a folder containing "Samples".
    juce::File dir = exeFile.getParentDirectory();
    for (int depth = 0; depth < 6; ++depth)
    {
        if (dir.getChildFile("Samples").isDirectory())
            return dir;
        auto parent = dir.getParentDirectory();
        if (parent == dir)
            break;
        dir = parent;
    }

   #if !JUCE_MAC
    // Windows/Linux: pustaka yang dipasang installer ke Documents (dipakai plugin VST3 di DAW).
    const juce::File userLib = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                                   .getChildFile("VLT Sadalaras");
    if (userLib.getChildFile("Samples").isDirectory())
        return userLib;

    // Dipasang installer untuk semua pengguna (selalu ada, tidak bergantung Documents/OneDrive).
    const juce::File sharedLib = juce::File::getSpecialLocation(juce::File::commonApplicationDataDirectory)
                                     .getChildFile("VLT Sadalaras");
    if (sharedLib.getChildFile("Samples").isDirectory())
        return sharedLib;
   #endif

    juce::File cwd = juce::File::getCurrentWorkingDirectory();
    if (cwd.getChildFile("Samples").isDirectory())
        return cwd;

    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
               .getChildFile("VLT Sadalaras");
}

juce::AudioProcessorValueTreeState::ParameterLayout
VLTSadalarasAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    juce::StringArray instrumentNames;
    for (const auto& info : InstrumentModel::getAllInstruments())
        instrumentNames.add(info.displayName);

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "instrument", 1 },
        "Instrument",
        instrumentNames,
        0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "laras", 1 },
        "Laras",
        juce::StringArray { "Slendro", "Pelog" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "variationMode", 1 },
        "Variation Mode",
        juce::StringArray { "Round-Robin", "Random", "Pilih Manual" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "attack", 1 },
        "Attack",
        juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f, 0.4f),
        0.005f,
        juce::AudioParameterFloatAttributes().withLabel("s")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "decay", 1 },
        "Decay",
        juce::NormalisableRange<float>(0.005f, 4.0f, 0.001f, 0.4f),
        0.50f,
        juce::AudioParameterFloatAttributes().withLabel("s")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "sustain", 1 },
        "Sustain",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        1.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "release", 1 },
        "Release",
        juce::NormalisableRange<float>(0.01f, 6.0f, 0.001f, 0.4f),
        0.80f,
        juce::AudioParameterFloatAttributes().withLabel("s")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "gain", 1 },
        "Master Gain",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.80f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "pitchCents", 1 },
        "Fine Pitch",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 1.0f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("ct")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "ombakCents", 1 },
        "Ombak Detune",
        juce::NormalisableRange<float>(0.0f, 25.0f, 0.5f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("ct")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "toneColor", 1 },
        "Warna Nada",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.01f),
        0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "eqLow", 1 },
        "EQ Low",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.5f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "eqMid", 1 },
        "EQ Mid",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.5f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "eqHigh", 1 },
        "EQ High",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.5f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "warmth", 1 },
        "Analog Warmth",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "pan", 1 },
        "Stereo Pan",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.01f),
        0.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "velCurve", 1 },
        "Velocity Curve",
        juce::StringArray { "Soft", "Normal", "Hard" },
        1));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "reverbRoom", 1 },
        "Reverb Room",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.48f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "reverbMix", 1 },
        "Reverb Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.22f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "pitetMode", 1 },
        "Pitet / Mute",
        false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "velocityLayer", 1 },
        "Velocity Layer",
        true));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "sampleStart", 1 },
        "Sample Start",
        juce::NormalisableRange<float>(0.0f, 1000.0f, 1.0f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "playbackMode", 1 },
        "Playback Mode",
        juce::StringArray { "Otomatis", "Klasik", "One-Shot" },
        0));

    return { params.begin(), params.end() };
}

void VLTSadalarasAudioProcessor::applySampleStartMs(float ms)
{
    const juce::ScopedLock lock(bankLock);
    samplerEngine.setGlobalStartMs(ms);
}

void VLTSadalarasAudioProcessor::setLibraryRoot(const juce::File& newRoot)
{
    {
        const juce::ScopedLock lock(bankLock);
        libraryRoot = newRoot;
    }
    presetManager.ensureFactoryPresets(getPresetsDirectory());
    reloadActiveBank();
}

juce::File VLTSadalarasAudioProcessor::getLibraryRoot() const
{
    const juce::ScopedLock lock(bankLock);
    return libraryRoot;
}

juce::File VLTSadalarasAudioProcessor::getPresetsDirectory() const
{
    return getLibraryRoot().getChildFile("Presets");
}

juce::Array<juce::File> VLTSadalarasAudioProcessor::getAvailablePresets() const
{
    return presetManager.listPresets(getPresetsDirectory());
}

bool VLTSadalarasAudioProcessor::savePresetToFile(const juce::File& presetFile) const
{
    juce::StringArray activeOrder;
    juce::String activeAlat;
    {
        const juce::ScopedLock lock(bankLock);
        const int idx = juce::jlimit(0, InstrumentModel::kInstrumentCount - 1, static_cast<int>(loadedInstrument));
        activeOrder = padOrder[idx];
        if (loadedInstrument == InstrumentId::Lainnya)
            activeAlat = lainnyaAlat;
    }
    return presetManager.savePreset(presetFile, activeOrder.isEmpty() ? nullptr : &activeOrder, activeAlat);
}

bool VLTSadalarasAudioProcessor::loadPresetFromFile(const juce::File& presetFile)
{
    juce::StringArray loadedOrder;
    bool hasOrder = false;
    juce::String loadedAlat;
    bool hasAlat = false;
    if (presetManager.loadPreset(presetFile, &loadedOrder, &hasOrder, &loadedAlat, &hasAlat))
    {
        int instIdx = 0;
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter("instrument")))
            instIdx = juce::jlimit(0, InstrumentModel::kInstrumentCount - 1, p->getIndex());

        {
            const juce::ScopedLock lock(bankLock);
            if (hasOrder)
                padOrder[instIdx] = loadedOrder;
            if (hasAlat && instIdx == static_cast<int>(InstrumentId::Lainnya))
                lainnyaAlat = loadedAlat;
        }
        reloadActiveBank();
        return true;
    }
    return false;
}

void VLTSadalarasAudioProcessor::reloadActiveBank()
{
    loadingBank.store(true);

    int instIdx = 0;
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter("instrument")))
        instIdx = p->getIndex();

    int larasIdx = 0;
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter("laras")))
        larasIdx = p->getIndex();

    const auto inst = static_cast<InstrumentId>(juce::jlimit(0, InstrumentModel::kInstrumentCount - 1, instIdx));
    const auto laras = static_cast<Laras>(juce::jlimit(0, 1, larasIdx));

    juce::File root;
    {
        const juce::ScopedLock lock(bankLock);
        root = libraryRoot;
    }

    juce::StringArray order;
    {
        const juce::ScopedLock lock(bankLock);
        order = padOrder[static_cast<int>(inst)];
    }
    juce::String alat;
    {
        const juce::ScopedLock lock(bankLock);
        alat = lainnyaAlat;
    }
    juce::StringArray hidden;
    {
        const juce::ScopedLock lock(settingsLock);
        hidden = hiddenSamplePaths;
    }
    auto newBank = bankLoader.loadBank(root, inst, laras, &samplingSession, &order, &alat, &hidden);

    // Terapkan Sample Start & mode putar: default global (parameter) lalu ditimpa setelan per pad.
    {
        float defaultStartMs = 0.0f;
        if (auto* v = apvts.getRawParameterValue("sampleStart"))
            defaultStartMs = v->load();
        int defaultModeIdx = 0;
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter("playbackMode")))
            defaultModeIdx = p->getIndex();

        const bool smartOneShot = isSmartOneShotInstrument(inst);
        const PlaybackMode globalMode = defaultModeIdx == 1 ? PlaybackMode::Klasik
                                     : defaultModeIdx == 2 ? PlaybackMode::OneShot
                                     : (smartOneShot ? PlaybackMode::OneShot : PlaybackMode::Klasik);

        const juce::ScopedLock lock(settingsLock);
        for (auto& slot : newBank->slots)
        {
            slot.startMs = juce::jlimit(0.0f, 1000.0f, defaultStartMs);
            slot.playbackMode = globalMode;
            slot.startOverridden = false;
            slot.modeOverridden = false;
            slot.sourceBpmOverridden = false;
            slot.stretchModeOverridden = false;
            const auto it = padMeta.find(padMetaKeyFor(inst, alat, slot.keyId));
            if (it == padMeta.end())
                continue;
            if (it->second.startMs >= 0.0f)
            {
                slot.startMs = juce::jlimit(0.0f, 1000.0f, it->second.startMs);
                slot.startOverridden = true;
            }
            if (it->second.mode >= 0)
            {
                slot.playbackMode = it->second.mode == 1 ? PlaybackMode::OneShot : PlaybackMode::Klasik;
                slot.modeOverridden = true;
            }
            if (it->second.sourceBpm >= 0.0f)
            {
                slot.sourceBpm = it->second.sourceBpm == 0.0f
                                     ? 0.0
                                     : static_cast<double>(juce::jlimit(20.0f, 300.0f, it->second.sourceBpm));
                slot.sourceBpmOverridden = true;
            }
            if (it->second.stretchMode >= 0)
            {
                slot.stretchMode = it->second.stretchMode == 1 ? TempoStretchMode::JagaNada
                                                               : TempoStretchMode::Varispeed;
                slot.stretchModeOverridden = true;
            }
        }
    }

    {
        const juce::ScopedLock lock(bankLock);
        activeBank = newBank;
        loadedInstrument = inst;
        loadedLaras = laras;
        samplerEngine.setBank(newBank);
        const juce::String customName = (inst == InstrumentId::Lainnya && alat.isNotEmpty()) ? alat : juce::String();
        if (selectedDemoKind == DemoSourceKind::PadPreview)
            demoPlayer.buildPadPreviewForBank(newBank, customName);
        else if (!demoPlayer.hasCustomMidi())
            demoPlayer.buildAdaptiveDemoForBank(newBank, customName);
        bankReloadNeeded.store(false);
    }

    updateReportedTailLength();
    loadingBank.store(false);
}

std::shared_ptr<LoadedInstrumentBank> VLTSadalarasAudioProcessor::getActiveBankSnapshot() const
{
    const juce::ScopedLock lock(bankLock);
    return activeBank;
}

juce::File VLTSadalarasAudioProcessor::getActiveInstrumentImageFile() const
{
    const juce::ScopedLock lock(bankLock);
    {
        const auto img = getAlatImageFile(activeImageKey());
        if (img.existsAsFile())
            return img;
    }
    return SampleBankLoader::findInstrumentImage(libraryRoot, loadedInstrument);
}

juce::String VLTSadalarasAudioProcessor::getLastTriggeredInfo() const
{
    return samplerEngine.getLastTriggeredInfo();
}

int VLTSadalarasAudioProcessor::getLastTriggeredMidiNote() const
{
    return samplerEngine.getLastTriggeredMidiNote();
}

int VLTSadalarasAudioProcessor::getLastTriggeredVariationIndex() const
{
    return samplerEngine.getLastTriggeredVariationIndex();
}

int VLTSadalarasAudioProcessor::getActiveVoiceCount() const
{
    return samplerEngine.getActiveVoiceCount();
}

std::shared_ptr<SampleVariation> VLTSadalarasAudioProcessor::getLastTriggeredVariation() const
{
    return samplerEngine.getLastTriggeredVariation();
}

void VLTSadalarasAudioProcessor::selectAndPreviewVariation(int midiNote, int variationIndex)
{
    samplerEngine.setManualVariationForNote(midiNote, variationIndex);
    samplerEngine.queuePreviewVariation(midiNote, variationIndex);
}

int VLTSadalarasAudioProcessor::getManualVariationForNote(int midiNote) const
{
    return samplerEngine.getManualVariationForNote(midiNote);
}

void VLTSadalarasAudioProcessor::setVirtualPitchBend(double normalizedMinusOneToOne)
{
    samplerEngine.setVirtualPitchBend(normalizedMinusOneToOne);
}

juce::StringArray VLTSadalarasAudioProcessor::midiLearnParamIds()
{
    return { "pitchCents", "ombakCents", "toneColor", "gain",
             "attack", "decay", "sustain", "release",
             "eqLow", "eqMid", "eqHigh", "warmth",
             "pan", "reverbRoom", "reverbMix" };
}

void VLTSadalarasAudioProcessor::startMidiLearn(const juce::String& paramId)
{
    const int idx = midiLearnParamIds().indexOf(paramId);
    if (idx < 0)
        return;
    {
        const juce::SpinLock::ScopedLockType lock(midiLearnLock);
        midiLearnLastMessage = "Menunggu gerakan CC pada controller MIDI untuk mengikat kenop ini...";
    }
    midiLearnArmed.store(idx);
    midiLearnVersion.fetch_add(1);
}

void VLTSadalarasAudioProcessor::cancelMidiLearn()
{
    if (midiLearnArmed.exchange(-1) >= 0)
    {
        {
            const juce::SpinLock::ScopedLockType lock(midiLearnLock);
            midiLearnLastMessage = "MIDI Learn dibatalkan.";
        }
        midiLearnVersion.fetch_add(1);
    }
}

void VLTSadalarasAudioProcessor::clearMidiLearn(const juce::String& paramId)
{
    const int idx = midiLearnParamIds().indexOf(paramId);
    if (idx < 0)
        return;
    const int oldCc = midiLearnCc[static_cast<size_t>(idx)].exchange(kMidiLearnNoCc);
    if (oldCc >= 0 && oldCc < 128)
        midiLearnCcToParam[static_cast<size_t>(oldCc)].store(-1);
    apvts.state.removeProperty("midiCC_" + paramId, nullptr);
    {
        const juce::SpinLock::ScopedLockType lock(midiLearnLock);
        midiLearnLastMessage = "Pemetaan MIDI dihapus untuk kenop ini.";
    }
    midiLearnVersion.fetch_add(1);
}

int VLTSadalarasAudioProcessor::getMidiLearnCc(const juce::String& paramId) const
{
    const int idx = midiLearnParamIds().indexOf(paramId);
    return idx < 0 ? kMidiLearnNoCc : midiLearnCc[static_cast<size_t>(idx)].load();
}

juce::String VLTSadalarasAudioProcessor::getMidiLearnTargetId() const
{
    const int idx = midiLearnArmed.load();
    return idx < 0 ? juce::String() : midiLearnParamIds()[idx];
}

juce::String VLTSadalarasAudioProcessor::getMidiLearnLastMessage() const
{
    const juce::SpinLock::ScopedLockType lock(midiLearnLock);
    return midiLearnLastMessage;
}

void VLTSadalarasAudioProcessor::processMidiLearn(const juce::MidiBuffer& midiMessages)
{
    const auto ids = midiLearnParamIds();
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (!msg.isController())
            continue;

        const int cc = msg.getControllerNumber();
        if (cc < 0 || cc > 127)
            continue;

        const int armed = midiLearnArmed.load();
        if (armed >= 0)
        {
            midiLearnArmed.store(-1);
            midiLearnPendingParam.store(armed);
            midiLearnPendingCc.store(cc);
            triggerAsyncUpdate();
            continue;
        }

        const int owner = midiLearnCcToParam[static_cast<size_t>(cc)].load();
        if (owner >= 0 && owner < kMidiLearnParamCount)
        {
            if (auto* param = midiLearnParamPtrs[static_cast<size_t>(owner)])
            {
                const float norm = static_cast<float>(msg.getControllerValue()) / 127.0f;
                param->setValueNotifyingHost(norm);
            }
        }
    }
}

void VLTSadalarasAudioProcessor::handleAsyncUpdate()
{
    const int idx = midiLearnPendingParam.exchange(-1);
    const int cc = midiLearnPendingCc.exchange(-1);
    if (idx < 0 || idx >= kMidiLearnParamCount || cc < 0 || cc > 127)
        return;

    const auto ids = midiLearnParamIds();
    const juce::String paramId = ids[idx];

    // Satu CC hanya untuk satu kenop: lepas ikatan lama bila CC itu sudah dipakai.
    const int prevOwner = midiLearnCcToParam[static_cast<size_t>(cc)].exchange(idx);
    if (prevOwner >= 0 && prevOwner != idx && prevOwner < kMidiLearnParamCount)
    {
        midiLearnCc[static_cast<size_t>(prevOwner)].store(kMidiLearnNoCc);
        apvts.state.removeProperty("midiCC_" + ids[prevOwner], nullptr);
    }
    const int prevCc = midiLearnCc[static_cast<size_t>(idx)].exchange(cc);
    if (prevCc >= 0 && prevCc < 128)
        midiLearnCcToParam[static_cast<size_t>(prevCc)].store(-1);

    apvts.state.setProperty("midiCC_" + paramId, cc, nullptr);
    midiLearnVersion.fetch_add(1);
    const juce::SpinLock::ScopedLockType lock(midiLearnLock);
    midiLearnLastMessage = "Kenop terikat ke MIDI CC " + juce::String(cc) + ".";
}

void VLTSadalarasAudioProcessor::loadMidiLearnFromState()
{
    const auto ids = midiLearnParamIds();
    for (int i = 0; i < kMidiLearnParamCount; ++i)
        midiLearnCc[static_cast<size_t>(i)].store(kMidiLearnNoCc);
    for (auto& ccOwner : midiLearnCcToParam)
        ccOwner.store(-1);

    for (int i = 0; i < kMidiLearnParamCount; ++i)
    {
        const int cc = static_cast<int>(apvts.state.getProperty("midiCC_" + ids[i], -1));
        if (cc < 0 || cc > 127)
            continue;
        if (midiLearnCcToParam[static_cast<size_t>(cc)].load() >= 0)
            continue;
        midiLearnCc[static_cast<size_t>(i)].store(cc);
        midiLearnCcToParam[static_cast<size_t>(cc)].store(i);
    }
    midiLearnVersion.fetch_add(1);
}

void VLTSadalarasAudioProcessor::resetPadOrder()
{
    {
        const juce::ScopedLock lock(bankLock);
        const int idx = juce::jlimit(0, InstrumentModel::kInstrumentCount - 1,
                                     static_cast<int>(loadedInstrument));
        padOrder[idx].clear();
    }
    reloadActiveBank();
}

void VLTSadalarasAudioProcessor::copyScopeSamples(float* dest, int numSamples) const
{
    const int n = juce::jmin(numSamples, kScopeSize);
    const int writeIdx = scopeWriteIndex.load();
    for (int i = 0; i < n; ++i)
    {
        const int idx = (writeIdx - n + i + kScopeSize) % kScopeSize;
        dest[i] = scopeBuffer[static_cast<size_t>(idx)];
    }
}

bool VLTSadalarasAudioProcessor::startRecordingWav(const juce::File& targetFile)
{
    stopRecordingWav();
    if (targetFile == juce::File())
        return false;

    targetFile.getParentDirectory().createDirectory();
    targetFile.deleteFile();

    if (auto fileStream = std::unique_ptr<juce::FileOutputStream>(targetFile.createOutputStream()))
    {
        juce::WavAudioFormat wavFormat;
        if (auto* writer = wavFormat.createWriterFor(fileStream.get(), currentSampleRate, 2, 24, {}, 0))
        {
            fileStream.release(); // writer takes ownership
            const juce::ScopedLock lock(recorderLock);
            threadedWriter = std::make_unique<juce::AudioFormatWriter::ThreadedWriter>(
                writer, recorderThread, 32768);
            currentRecordingFile = targetFile;
            recordingActive.store(true);
            return true;
        }
    }
    return false;
}

juce::File VLTSadalarasAudioProcessor::stopRecordingWav()
{
    recordingActive.store(false);
    juce::File finished;
    {
        const juce::ScopedLock lock(recorderLock);
        threadedWriter.reset();
        finished = currentRecordingFile;
        currentRecordingFile = juce::File();
    }
    if (finished.existsAsFile())
    {
        const juce::ScopedLock lock(bankLock);
        lastRecordedWavFile = finished;
    }
    return finished;
}

juce::File VLTSadalarasAudioProcessor::getLastRecordedWavFile() const
{
    const juce::ScopedLock lock(bankLock);
    return lastRecordedWavFile;
}

std::vector<VLTSadalarasAudioProcessor::DemoSourceItem> VLTSadalarasAudioProcessor::getAvailableDemoSources() const
{
    std::vector<DemoSourceItem> items;
    const juce::File root = getLibraryRoot();
    std::map<juce::String, juce::File> nameIndex;
    bool indexBuilt = false;

    // 1. Rekaman pada baris DEMO di Sesi Excel
    for (const auto& r : samplingSession.rows)
    {
        if (!r.instrumen.trim().equalsIgnoreCase("DEMO"))
            continue;
        if (r.wavPath.trim().isEmpty())
            continue;

        const juce::File f = SampleBankLoader::resolveWavPath(r.wavPath, root, &samplingSession, nameIndex, indexBuilt);
        DemoSourceItem item;
        item.kind = DemoSourceKind::AudioFile;
        item.group = "Sesi DEMO";
        item.label = r.teknikArtikulasi.trim().isNotEmpty()
                         ? r.teknikArtikulasi.trim()
                         : r.wavPath.replaceCharacter('\\', '/').fromLastOccurrenceOf("/", false, false);
        item.file = f;
        item.missing = !f.existsAsFile();
        items.push_back(std::move(item));
    }

    // 2. Rekaman audio tersimpan di folder Recordings (pustaka & folder pengguna)
    juce::StringArray seenPaths;
    auto collectDir = [&](const juce::File& dir)
    {
        if (!dir.isDirectory())
            return;
        juce::Array<juce::File> files;
        dir.findChildFiles(files, juce::File::findFiles, true, SampleBankLoader::getAudioWildcard());
        std::sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b)
        {
            return a.getLastModificationTime() > b.getLastModificationTime();
        });
        for (const auto& f : files)
        {
            const juce::String key = f.getFullPathName().toLowerCase();
            if (seenPaths.contains(key))
                continue;
            seenPaths.add(key);
            DemoSourceItem item;
            item.kind = DemoSourceKind::AudioFile;
            item.group = "Rekaman Tersimpan";
            item.label = f.getFileNameWithoutExtension().replaceCharacter('_', ' ');
            item.file = f;
            items.push_back(std::move(item));
        }
    };

    const juce::File lastRec = getLastRecordedWavFile();
    if (lastRec.existsAsFile())
    {
        seenPaths.add(lastRec.getFullPathName().toLowerCase());
        DemoSourceItem item;
        item.kind = DemoSourceKind::AudioFile;
        item.group = "Rekaman Tersimpan";
        item.label = lastRec.getFileNameWithoutExtension().replaceCharacter('_', ' ') + " (Terbaru)";
        item.file = lastRec;
        items.push_back(std::move(item));
    }
    collectDir(getUserRecordingsDirectory());
    collectDir(root.getChildFile("Recordings"));

    // 3. Rekaman audio pada pad instrumen aktif
    if (auto bank = getActiveBankSnapshot())
    {
        juce::StringArray seenPadFiles;
        for (const auto& slot : bank->slots)
        {
            for (size_t vi = 0; vi < slot.variations.size(); ++vi)
            {
                const auto& v = slot.variations[vi];
                if (v == nullptr || !v->sourceFile.existsAsFile())
                    continue;
                const juce::String key = v->sourceFile.getFullPathName().toLowerCase();
                if (seenPadFiles.contains(key))
                    continue;
                seenPadFiles.add(key);
                DemoSourceItem item;
                item.kind = DemoSourceKind::AudioFile;
                item.group = "Pad Instrumen Aktif";
                item.label = slot.label + " - " + v->fileName;
                item.file = v->sourceFile;
                items.push_back(std::move(item));
            }
        }
    }

    return items;
}

juce::String VLTSadalarasAudioProcessor::selectDemoAudioFile(const juce::File& file, bool autoStart)
{
    stopAllDemoAndPreview();

    juce::String err;
    if (!audioDemoPlayer.loadAudioFile(file, err))
        return err;

    audioDemoPlayer.setLooping(demoLooping.load());
    {
        const juce::ScopedLock lock(bankLock);
        selectedDemoKind = DemoSourceKind::AudioFile;
        selectedDemoFile = file;
        userSelectedDemoSource = true;
    }

    if (autoStart && !audioDemoPlayer.start())
        return "Gagal memulai pemutaran rekaman demo.";

    return {};
}

void VLTSadalarasAudioProcessor::setDemoRandomGroupEnabled(int groupIndex, bool enabled)
{
    if (groupIndex < 0 || groupIndex >= kDemoRandomGroupCount)
        return;
    demoRandomGroupEnabled[groupIndex] = enabled;
    static const char* keys[kDemoRandomGroupCount] = { "demoRandomSesi", "demoRandomRec", "demoRandomPad" };
    setAppSetting(keys[groupIndex], enabled ? "1" : "0");
}

bool VLTSadalarasAudioProcessor::isDemoRandomGroupEnabled(int groupIndex) const
{
    if (groupIndex < 0 || groupIndex >= kDemoRandomGroupCount)
        return false;
    return demoRandomGroupEnabled[groupIndex];
}

juce::String VLTSadalarasAudioProcessor::playRandomDemoRecording(bool autoStart)
{
    static const char* groupNames[kDemoRandomGroupCount] = { "Sesi DEMO", "Rekaman Tersimpan", "Pad Instrumen Aktif" };

    const auto sources = getAvailableDemoSources();
    std::vector<juce::File> candidates;
    for (const auto& s : sources)
    {
        if (s.kind != DemoSourceKind::AudioFile || s.missing || !s.file.existsAsFile())
            continue;
        int groupIdx = -1;
        for (int i = 0; i < kDemoRandomGroupCount; ++i)
            if (s.group == groupNames[i]) { groupIdx = i; break; }
        if (groupIdx < 0 || !demoRandomGroupEnabled[groupIdx])
            continue;
        if (std::find(candidates.begin(), candidates.end(), s.file) == candidates.end())
            candidates.push_back(s.file);
    }

    if (candidates.empty())
        return "Tidak ada rekaman untuk diundi. Centang minimal satu sumber di Demo > Sumber Acak.";

    // Hindari pengulangan sampai semua kandidat terputar; setelah habis, kocok ulang dari awal.
    std::vector<juce::File> fresh;
    for (const auto& f : candidates)
        if (!demoRandomHistory.contains(f.getFullPathName(), true))
            fresh.push_back(f);
    if (fresh.empty())
    {
        demoRandomHistory.clear();
        fresh = candidates;
    }

    const int pick = juce::Random::getSystemRandom().nextInt(static_cast<int>(fresh.size()));
    const juce::File chosen = fresh[static_cast<size_t>(pick)];
    demoRandomHistory.addIfNotAlreadyThere(chosen.getFullPathName(), true);
    return selectDemoAudioFile(chosen, autoStart);
}

juce::String VLTSadalarasAudioProcessor::addDemoRecordingToSession(const juce::File& file)
{
    if (!SampleBankLoader::isSupportedAudioFile(file))
        return "Berkas audio tidak didukung. Gunakan .wav, .aif, .aiff, atau .flac.";

    // Hindari duplikasi baris DEMO dengan berkas yang sama
    for (const auto& r : samplingSession.rows)
        if (r.instrumen.trim().equalsIgnoreCase("DEMO") && r.wavPath.equalsIgnoreCase(file.getFullPathName()))
            return {};

    auto snap = captureSnapshot();
    SamplingSessionRow row;
    row.no = juce::String(samplingSession.rows.size() + 1);
    row.instrumen = "DEMO";
    row.laras = "Slendro / Pelog";
    row.motifRagam = "Rekaman Demo";
    row.teknikArtikulasi = file.getFileNameWithoutExtension().replaceCharacter('_', ' ');
    row.keterangan = "Rekaman demo audio yang ditambahkan pengguna.";
    row.mic = "Master Mix";
    row.player = "Tim Rekaman";
    row.wavPath = file.getFullPathName();
    samplingSession.rows.push_back(std::move(row));
    commitPadEdit(std::move(snap));
    return {};
}

void VLTSadalarasAudioProcessor::selectDemoPadPreview(bool autoStart)
{
    stopAllDemoAndPreview();
    auto bank = getActiveBankSnapshot();
    const juce::String customName = (bank != nullptr && bank->instrument == InstrumentId::Lainnya)
                                        ? getLainnyaAlat()
                                        : juce::String();
    demoPlayer.clearCustomMidi();
    demoPlayer.buildPadPreviewForBank(bank, customName);
    demoPlayer.setLooping(demoLooping.load());
    {
        const juce::ScopedLock lock(bankLock);
        selectedDemoKind = DemoSourceKind::PadPreview;
        selectedDemoFile = juce::File();
        userSelectedDemoSource = true;
    }
    if (autoStart)
        demoPlayer.start();
}

void VLTSadalarasAudioProcessor::selectDemoAdaptiveMidi(bool autoStart)
{
    stopAllDemoAndPreview();
    auto bank = getActiveBankSnapshot();
    const juce::String customName = (bank != nullptr && bank->instrument == InstrumentId::Lainnya)
                                        ? getLainnyaAlat()
                                        : juce::String();
    demoPlayer.clearCustomMidi();
    demoPlayer.buildAdaptiveDemoForBank(bank, customName);
    demoPlayer.setLooping(true);
    {
        const juce::ScopedLock lock(bankLock);
        selectedDemoKind = DemoSourceKind::AdaptiveMidi;
        selectedDemoFile = juce::File();
        userSelectedDemoSource = true;
    }
    if (autoStart)
        demoPlayer.start();
}

juce::String VLTSadalarasAudioProcessor::toggleDemoPlayback()
{
    if (isAnyDemoPlaying())
    {
        stopAllDemoAndPreview();
        return {};
    }

    stopSessionPreviewAudio();

    DemoSourceKind kindNow;
    juce::File fileNow;
    bool explicitChoice = false;
    {
        const juce::ScopedLock lock(bankLock);
        kindNow = selectedDemoKind;
        fileNow = selectedDemoFile;
        explicitChoice = userSelectedDemoSource;
    }

    // Jika pengguna belum memilih sumber secara manual dan ada rekaman DEMO valid di sesi, utamakan rekaman tersebut.
    if (!explicitChoice)
    {
        for (const auto& item : getAvailableDemoSources())
        {
            if (item.group == "Sesi DEMO" && !item.missing && item.file.existsAsFile())
                return selectDemoAudioFile(item.file, true);
        }
    }

    if (kindNow == DemoSourceKind::AudioFile && fileNow != juce::File())
        return selectDemoAudioFile(fileNow, true);

    if (kindNow == DemoSourceKind::PadPreview)
    {
        selectDemoPadPreview(true);
        return {};
    }

    if (kindNow == DemoSourceKind::ExternalMidi && demoPlayer.hasCustomMidi())
    {
        demoPlayer.setLooping(demoLooping.load());
        demoPlayer.start();
        return {};
    }

    selectDemoAdaptiveMidi(true);
    return {};
}

void VLTSadalarasAudioProcessor::toggleMidiDemo()
{
    toggleDemoPlayback();
}

void VLTSadalarasAudioProcessor::stopMidiDemo()
{
    demoPlayer.stop();
    audioDemoPlayer.stop();
}

void VLTSadalarasAudioProcessor::stopAllDemoAndPreview()
{
    demoPlayer.stop();
    audioDemoPlayer.stop();
    sessionPreviewPlayer.stop();
}

bool VLTSadalarasAudioProcessor::loadExternalMidiDemo(const juce::File& midiFile)
{
    stopAllDemoAndPreview();
    if (demoPlayer.loadMidiFile(midiFile))
    {
        demoPlayer.setLooping(demoLooping.load());
        {
            const juce::ScopedLock lock(bankLock);
            selectedDemoKind = DemoSourceKind::ExternalMidi;
            selectedDemoFile = midiFile;
            userSelectedDemoSource = true;
        }
        demoPlayer.start();
        return true;
    }
    return false;
}

juce::String VLTSadalarasAudioProcessor::getActiveDemoLabel() const
{
    if (audioDemoPlayer.isPlaying())
        return audioDemoPlayer.getClipName();

    DemoSourceKind kindNow;
    juce::File fileNow;
    {
        const juce::ScopedLock lock(bankLock);
        kindNow = selectedDemoKind;
        fileNow = selectedDemoFile;
    }
    if (kindNow == DemoSourceKind::AudioFile && fileNow != juce::File())
        return fileNow.getFileNameWithoutExtension().replaceCharacter('_', ' ');
    return demoPlayer.getSequenceName();
}

juce::String VLTSadalarasAudioProcessor::getActiveDemoSourceKey() const
{
    const juce::ScopedLock lock(bankLock);
    if (selectedDemoKind == DemoSourceKind::AudioFile && selectedDemoFile != juce::File())
        return "audio:" + selectedDemoFile.getFullPathName().toLowerCase();
    if (selectedDemoKind == DemoSourceKind::PadPreview)
        return "pad_preview";
    if (selectedDemoKind == DemoSourceKind::ExternalMidi)
        return "ext_midi";
    return "adaptive_midi";
}

juce::File VLTSadalarasAudioProcessor::getSelectedDemoAudioFile() const
{
    const juce::ScopedLock lock(bankLock);
    return (selectedDemoKind == DemoSourceKind::AudioFile) ? selectedDemoFile : juce::File();
}

void VLTSadalarasAudioProcessor::setDemoLooping(bool shouldLoop)
{
    demoLooping.store(shouldLoop);
    audioDemoPlayer.setLooping(shouldLoop);
    demoPlayer.setLooping(shouldLoop);
}

void VLTSadalarasAudioProcessor::setDemoTempoBpm(double bpm)
{
    demoPlayer.setTempoBpm(bpm);
}

bool VLTSadalarasAudioProcessor::isTempoFollowingHost() const noexcept
{
    return followHostTransport.load() && hostTempoValid.load() && hostTempoBpm.load() > 0.0;
}

void VLTSadalarasAudioProcessor::setFollowHostTransport(bool shouldFollow)
{
    followHostTransport.store(shouldFollow);
    demoPlayer.setFollowHostTransport(shouldFollow);
    setAppSetting("tempoFollowHost", shouldFollow ? "1" : "0");
}

double VLTSadalarasAudioProcessor::getTailLengthSeconds() const
{
    return reportedTailSeconds.load();
}

void VLTSadalarasAudioProcessor::updateReportedTailLength()
{
    // Ekor = sampel terpanjang di bank aktif (dikurangi Sample Start) + ruang reverb, dibatasi 8 detik.
    double longest = 0.0;
    {
        const juce::ScopedLock lock(bankLock);
        if (activeBank != nullptr)
        {
            for (const auto& slot : activeBank->slots)
            {
                for (const auto& v : slot.variations)
                {
                    if (v == nullptr || v->sampleRate <= 0.0)
                        continue;
                    const double dur = static_cast<double>(v->buffer.getNumSamples()) / v->sampleRate;
                    longest = juce::jmax(longest, dur - static_cast<double>(slot.startMs) * 0.001);
                }
            }
        }
    }
    const double tail = longest > 0.0 ? juce::jlimit(2.0, 8.0, longest + 1.5) : 0.0;
    reportedTailSeconds.store(tail);
}

void VLTSadalarasAudioProcessor::updateHostTempoFromPlayhead()
{
    auto* ph = getPlayHead();
    if (ph == nullptr)
        return;

    const auto pos = ph->getPosition();
    if (!pos.hasValue())
        return;

    if (const auto bpm = pos->getBpm(); bpm.hasValue() && *bpm > 0.0)
    {
        hostTempoBpm.store(*bpm);
        hostTempoValid.store(true);
    }

    if (const auto ppq = pos->getPpqPosition(); ppq.hasValue())
        hostPpqBeats.store(*ppq);

    hostTransportPlaying.store(pos->getIsPlaying());

    if (const auto ts = pos->getTimeSignature(); ts.hasValue() && ts->numerator > 0)
        hostBeatsPerBar.store(ts->numerator);
    else
        hostBeatsPerBar.store(4);

    demoPlayer.setHostTempo(hostTempoBpm.load(), hostPpqBeats.load(),
                            hostTransportPlaying.load(), hostBeatsPerBar.load());
}

juce::String VLTSadalarasAudioProcessor::toggleSessionPreviewAudio(const juce::File& audioFile)
{
    if (sessionPreviewPlayer.isPlaying() && sessionPreviewPlayer.getLoadedFile() == audioFile)
    {
        sessionPreviewPlayer.stop();
        return {};
    }

    stopAllDemoAndPreview();

    juce::String err;
    if (!sessionPreviewPlayer.loadAudioFile(audioFile, err))
        return err;

    sessionPreviewPlayer.setLooping(false);
    if (!sessionPreviewPlayer.start())
        return "Gagal memulai pratinjau audio.";
    return {};
}

void VLTSadalarasAudioProcessor::stopSessionPreviewAudio()
{
    sessionPreviewPlayer.stop();
}

juce::String VLTSadalarasAudioProcessor::getActiveSessionSummaryForInstrument(InstrumentId inst) const
{
    int matchCount = 0;
    juce::String player, mic;
    for (const auto& r : samplingSession.rows)
    {
        if (InstrumentModel::sessionNameMatchesInstrument(inst, r.instrumen))
        {
            ++matchCount;
            if (player.isEmpty() && r.player.isNotEmpty() && r.player != "-")
                player = r.player;
            if (mic.isEmpty() && r.mic.isNotEmpty())
                mic = r.mic;
        }
    }

    juce::String summary = "Sesi: " + samplingSession.sessionTitle;
    if (matchCount > 0)
    {
        summary += " (" + juce::String(matchCount) + " teknik";
        if (player.isNotEmpty()) summary += ", Player: " + player;
        if (mic.isNotEmpty())    summary += ", Mic: " + mic;
        summary += ")";
    }
    return summary;
}

void VLTSadalarasAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const juce::ScopedLock lock(bankLock);
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    samplerEngine.prepareToPlay(currentSampleRate);
    if (activeBank != nullptr)
    {
        samplerEngine.setBank(activeBank);
        const juce::String customName = (activeBank->instrument == InstrumentId::Lainnya) ? lainnyaAlat : juce::String();
        if (selectedDemoKind == DemoSourceKind::PadPreview)
            demoPlayer.buildPadPreviewForBank(activeBank, customName);
        else if (!demoPlayer.hasCustomMidi())
            demoPlayer.buildAdaptiveDemoForBank(activeBank, customName);
    }

    demoPlayer.prepareToPlay(currentSampleRate);
    audioDemoPlayer.prepareToPlay(currentSampleRate, samplesPerBlock);
    sessionPreviewPlayer.prepareToPlay(currentSampleRate, samplesPerBlock);
    recStereoScratch.setSize(2, juce::jmax(1024, samplesPerBlock), false, true, true);

    toneFilterL.reset();
    toneFilterR.reset();
    eqLowL.reset();  eqLowR.reset();
    eqMidL.reset();  eqMidR.reset();
    eqHighL.reset(); eqHighR.reset();
    lastToneColor = -999.0f;
    lastEqLow = lastEqMid = lastEqHigh = -999.0f;

    reverb.setSampleRate(currentSampleRate);
    reverb.reset();

    gainSmoothed.reset(currentSampleRate, 0.02);
    gainSmoothed.setCurrentAndTargetValue(apvts.getRawParameterValue("gain")->load());
}

void VLTSadalarasAudioProcessor::releaseResources()
{
    keyboardState.reset();
    stopAllDemoAndPreview();
    audioDemoPlayer.releaseResources();
    sessionPreviewPlayer.releaseResources();
    const juce::ScopedLock lock(bankLock);
    samplerEngine.allNotesOff();
    reverb.reset();
}

bool VLTSadalarasAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono()
        || out == juce::AudioChannelSet::stereo();
}

void VLTSadalarasAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    buffer.clear();
    updateHostTempoFromPlayhead();
    // BPM efektif (host DAW atau tempo internal) dipakai demo MIDI sekaligus sampler
    // supaya rekaman bertag tempo ikut berubah tempo bersama DAW.
    samplerEngine.setTempoBpm(getEffectiveTempoBpm());
    demoPlayer.renderMidi(midiMessages, buffer.getNumSamples());
    keyboardState.processNextMidiBuffer(midiMessages, 0, buffer.getNumSamples(), true);
    processMidiLearn(midiMessages);

    // MIDI Out: teruskan nada yang dimainkan (host, papan ketik layar, atau pad) ke DAW.
    juce::MidiBuffer midiOut;
    for (const auto metadata : midiMessages)
    {
        const auto m = metadata.getMessage();
        if (m.isNoteOnOrOff() || m.isPitchWheel())
            midiOut.addEvent(m, metadata.samplePosition);
    }

    const float attack     = apvts.getRawParameterValue("attack")->load();
    const float decay      = apvts.getRawParameterValue("decay")->load();
    const float sustain    = apvts.getRawParameterValue("sustain")->load();
    const float release    = apvts.getRawParameterValue("release")->load();
    const float gain       = apvts.getRawParameterValue("gain")->load();
    const float pitchCents = apvts.getRawParameterValue("pitchCents")->load();
    const float ombakCents = apvts.getRawParameterValue("ombakCents")->load();
    const float toneColor  = apvts.getRawParameterValue("toneColor")->load();
    const float eqLowDb    = apvts.getRawParameterValue("eqLow")->load();
    const float eqMidDb    = apvts.getRawParameterValue("eqMid")->load();
    const float eqHighDb   = apvts.getRawParameterValue("eqHigh")->load();
    const float warmth     = apvts.getRawParameterValue("warmth")->load();
    const float pan        = apvts.getRawParameterValue("pan")->load();
    const float reverbRoom = apvts.getRawParameterValue("reverbRoom")->load();
    const float reverbMix  = apvts.getRawParameterValue("reverbMix")->load();
    const bool pitet       = apvts.getRawParameterValue("pitetMode")->load() > 0.5f;
    const bool velLayer    = apvts.getRawParameterValue("velocityLayer")->load() > 0.5f;
    int varModeIdx = 0;
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter("variationMode")))
        varModeIdx = p->getIndex();
    const auto varMode = static_cast<VariationMode>(juce::jlimit(0, 2, varModeIdx));

    int velCurveIdx = 1;
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter("velCurve")))
        velCurveIdx = p->getIndex();

    const juce::ScopedTryLock tryLock(bankLock);
    if (tryLock.isLocked())
    {
        const float sampleStartMs = apvts.getRawParameterValue("sampleStart")->load();
        int playbackModeIdx = 0;
        if (auto* pb = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter("playbackMode")))
            playbackModeIdx = pb->getIndex();
        const bool smartOneShot = activeBank != nullptr && isSmartOneShotInstrument(activeBank->instrument);
        const bool globalOneShot = playbackModeIdx == 2 || (playbackModeIdx == 0 && smartOneShot);
        samplerEngine.setGlobalPlaybackDefaults(sampleStartMs, globalOneShot);

        samplerEngine.updateParameters(attack, decay, sustain, release,
                                       varMode, pitet, velLayer, pitchCents, ombakCents, velCurveIdx);
        samplerEngine.renderBlock(buffer, midiMessages);
    }

    // Tone Color (Warna Nada): warm dark shelf (-1..0) to bright metallic shelf (0..+1); bypassed at 0.
    if (std::abs(toneColor) > 0.015f)
    {
        if (std::abs(toneColor - lastToneColor) > 0.005f)
        {
            const double shelfFreq = toneColor < 0.0f ? 2100.0 : 2800.0;
            const float gainDb = toneColor < 0.0f ? (toneColor * 9.0f) : (toneColor * 7.0f);
            const auto coeffs = juce::IIRCoefficients::makeHighShelf(
                currentSampleRate, shelfFreq, 0.707, juce::Decibels::decibelsToGain(gainDb));
            toneFilterL.setCoefficients(coeffs);
            toneFilterR.setCoefficients(coeffs);
            lastToneColor = toneColor;
        }

        if (buffer.getNumChannels() >= 2)
        {
            toneFilterL.processSamples(buffer.getWritePointer(0), buffer.getNumSamples());
            toneFilterR.processSamples(buffer.getWritePointer(1), buffer.getNumSamples());
        }
        else if (buffer.getNumChannels() == 1)
        {
            toneFilterL.processSamples(buffer.getWritePointer(0), buffer.getNumSamples());
        }
    }

    // 3-Band Musical EQ (Low 180 Hz, Mid 1100 Hz, High 5500 Hz)
    auto applyEqBand = [&](float db, float& lastDb, juce::IIRFilter& fl, juce::IIRFilter& fr,
                           int bandType, double freq)
    {
        if (std::abs(db) <= 0.05f)
            return;
        if (std::abs(db - lastDb) > 0.05f)
        {
            const float linGain = juce::Decibels::decibelsToGain(db);
            juce::IIRCoefficients c;
            if (bandType == 0)      c = juce::IIRCoefficients::makeLowShelf(currentSampleRate, freq, 0.707, linGain);
            else if (bandType == 1) c = juce::IIRCoefficients::makePeakFilter(currentSampleRate, freq, 1.0, linGain);
            else                    c = juce::IIRCoefficients::makeHighShelf(currentSampleRate, freq, 0.707, linGain);
            fl.setCoefficients(c);
            fr.setCoefficients(c);
            lastDb = db;
        }
        if (buffer.getNumChannels() >= 2)
        {
            fl.processSamples(buffer.getWritePointer(0), buffer.getNumSamples());
            fr.processSamples(buffer.getWritePointer(1), buffer.getNumSamples());
        }
        else if (buffer.getNumChannels() == 1)
        {
            fl.processSamples(buffer.getWritePointer(0), buffer.getNumSamples());
        }
    };
    applyEqBand(eqLowDb,  lastEqLow,  eqLowL,  eqLowR,  0, 180.0);
    applyEqBand(eqMidDb,  lastEqMid,  eqMidL,  eqMidR,  1, 1100.0);
    applyEqBand(eqHighDb, lastEqHigh, eqHighL, eqHighR, 2, 5500.0);

    // Analog Warmth (gentle tanh preamp saturation)
    if (warmth > 0.01f)
    {
        const float drive = 1.0f + warmth * 3.2f;
        const float norm  = 1.0f / std::tanh(drive);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            float* ptr = buffer.getWritePointer(ch);
            for (int s = 0; s < buffer.getNumSamples(); ++s)
                ptr[s] = std::tanh(ptr[s] * drive) * norm;
        }
    }

    if (reverbMix > 0.001f)
    {
        juce::Reverb::Parameters rp;
        rp.roomSize = reverbRoom;
        rp.damping = 0.45f;
        rp.wetLevel = reverbMix * 0.65f;
        rp.dryLevel = 1.0f - (reverbMix * 0.35f);
        rp.width = 0.85f;
        rp.freezeMode = 0.0f;
        reverb.setParameters(rp);

        if (buffer.getNumChannels() >= 2)
            reverb.processStereo(buffer.getWritePointer(0), buffer.getWritePointer(1), buffer.getNumSamples());
        else if (buffer.getNumChannels() == 1)
            reverb.processMono(buffer.getWritePointer(0), buffer.getNumSamples());
    }

    // Constant-power Stereo Pan
    if (buffer.getNumChannels() >= 2 && std::abs(pan) > 0.005f)
    {
        const float angle = (pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi;
        buffer.applyGain(0, 0, buffer.getNumSamples(), std::cos(angle) * 1.4142135f);
        buffer.applyGain(1, 0, buffer.getNumSamples(), std::sin(angle) * 1.4142135f);
    }

    gainSmoothed.setTargetValue(gain);
    gainSmoothed.applyGain(buffer, buffer.getNumSamples());

    const int n = buffer.getNumSamples();

    // Real-time safe WAV recording (merekam permainan instrumen saja, sebelum mix Demo/Pratinjau Sesi dry)
    if (recordingActive.load() && n > 0)
    {
        const juce::ScopedTryLock recLock(recorderLock);
        if (recLock.isLocked() && threadedWriter != nullptr)
        {
            if (buffer.getNumChannels() >= 2)
            {
                threadedWriter->write(buffer.getArrayOfReadPointers(), n);
            }
            else if (buffer.getNumChannels() == 1)
            {
                const int count = juce::jmin(n, recStereoScratch.getNumSamples());
                recStereoScratch.copyFrom(0, 0, buffer, 0, 0, count);
                recStereoScratch.copyFrom(1, 0, buffer, 0, 0, count);
                threadedWriter->write(recStereoScratch.getArrayOfReadPointers(), count);
            }
        }
    }

    // Mix Demo Audio & Pratinjau Sesi Excel secara dry (post-FX) dengan tetap mengikuti Master Gain
    audioDemoPlayer.renderMixInto(buffer, gain);
    sessionPreviewPlayer.renderMixInto(buffer, gain);

    if (buffer.getNumChannels() >= 2)
    {
        outputLevelL.store(buffer.getMagnitude(0, 0, n));
        outputLevelR.store(buffer.getMagnitude(1, 0, n));
    }
    else if (buffer.getNumChannels() == 1)
    {
        const float mag = buffer.getMagnitude(0, 0, n);
        outputLevelL.store(mag);
        outputLevelR.store(mag);
    }

    // Push decimated samples into live oscilloscope ring buffer
    if (n > 0 && buffer.getNumChannels() >= 1)
    {
        const float* ch0 = buffer.getReadPointer(0);
        int wIdx = scopeWriteIndex.load();
        const int stride = juce::jmax(1, n / 32);
        for (int s = 0; s < n; s += stride)
        {
            scopeBuffer[static_cast<size_t>(wIdx)] = ch0[s];
            wIdx = (wIdx + 1) % kScopeSize;
        }
        scopeWriteIndex.store(wIdx);
    }

    midiMessages.swapWith(midiOut);
}

juce::AudioProcessorEditor* VLTSadalarasAudioProcessor::createEditor()
{
    return new VLTSadalarasAudioProcessorEditor(*this);
}

void VLTSadalarasAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("libraryRoot", getLibraryRoot().getFullPathName(), nullptr);
    {
        const juce::ScopedLock lock(bankLock);
        state.setProperty("lainnyaAlat", lainnyaAlat, nullptr);
        for (int i = 0; i < InstrumentModel::kInstrumentCount; ++i)
            state.setProperty("padOrder" + juce::String(i), padOrder[i].joinIntoString("|"), nullptr);
    }
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void VLTSadalarasAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml(*xmlState);
        const juce::String savedRoot = tree.getProperty("libraryRoot").toString();
        {
            const juce::ScopedLock lock(bankLock);
            lainnyaAlat = tree.getProperty("lainnyaAlat").toString();
            for (int i = 0; i < InstrumentModel::kInstrumentCount; ++i)
            {
                padOrder[i].clear();
                const juce::String saved = tree.getProperty("padOrder" + juce::String(i)).toString();
                if (saved.isNotEmpty())
                    padOrder[i].addTokens(saved, "|", "");
            }
        }
        apvts.replaceState(tree);
        loadMidiLearnFromState();
        if (savedRoot.isNotEmpty())
        {
            const juce::File savedLibrary(savedRoot);
            // State bisa berasal dari folder yang sudah dipindah/dihapus (mis. proyek
            // dari komputer lain atau aplikasi yang sempat dibuka dari DMG).
            setLibraryRoot(isUsableLibraryRoot(savedLibrary) ? savedLibrary
                                                             : detectDefaultLibraryRoot());
        }
        else
        {
            reloadActiveBank();
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VLTSadalarasAudioProcessor();
}
