#include "../host/i18n.hpp"

#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

int main() {
    namespace fs = std::filesystem;
    const fs::path root = fs::current_path();
    nocturne::i18n::init(root, "es");

    const auto langs = nocturne::i18n::available_languages();
    assert(langs.size() >= 3);
    assert(langs[0].code == "en");

    assert(nocturne::i18n::active_code() == "es");
    assert(nocturne::i18n::active_native_name() == "Espa\xC3\xB1ol");
    assert(nocturne::i18n::tr("qm.main.resume", "Resume Game") == "Reanudar partida");
    assert(nocturne::i18n::tr("nonexistent.key", "Fallback") == "Fallback");
    assert(nocturne::i18n::tr_fmt("launcher.lang_prefix", "Lang: {0}", {"Espa\xC3\xB1ol"}) == "Idioma: Espa\xC3\xB1ol");

    assert(nocturne::i18n::set_language("it"));
    assert(nocturne::i18n::active_code() == "it");
    assert(nocturne::i18n::tr("qm.main.resume", "Resume Game") == "Riprendi partita");

    // Unknown language cleanly falls back to English
    assert(!nocturne::i18n::set_language("xx_unknown"));
    assert(nocturne::i18n::active_code() == "en");
    assert(nocturne::i18n::tr("qm.main.resume", "Resume Game") == "Resume Game");

    // Test \uXXXX + UTF-8 BOM + achievement ID lookup in a temp pack
    const fs::path tmp = fs::temp_directory_path() / "nocturne_i18n_test";
    fs::create_directories(tmp / "assets" / "lang");
    {
        std::ofstream f(tmp / "assets" / "lang" / "fr.json", std::ios::binary);
        f << "\xEF\xBB\xBF"
          << R"({"_meta":{"code":"fr","name":"French","native_name":"Fran\u00e7ais"},"strings":{"ach.demo.title":"R\u00e9veil"}})";
    }
    nocturne::i18n::init(tmp, "fr");
    assert(nocturne::i18n::active_code() == "fr");
    assert(nocturne::i18n::active_native_name() == "Fran\xC3\xA7" "ais");
    assert(nocturne::i18n::tr_ach_title("demo", "Awakening") == "R\xC3\xA9veil");
    assert(nocturne::i18n::tr_ach_desc("demo", "Default Desc") == "Default Desc");

    std::error_code ec;
    fs::remove_all(tmp, ec);
    std::printf("i18n_test: ALL PASSED\n");
    return 0;
}
