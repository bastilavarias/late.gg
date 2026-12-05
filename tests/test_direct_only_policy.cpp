#include "app/app_settings.hpp"
#include "app/companion_settings.hpp"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <unistd.h>

using namespace pipensx;

int main() {
    char directory[] = "/tmp/lategg-direct-only-XXXXXX";
    assert(mkdtemp(directory));
    const std::string path = std::string(directory) + "/settings.json";
    std::string error;

    AppSettings settings(path, "");
    assert(settings.load(error));
    assert(settings.get().torrentingEnabled);

    {
        std::ofstream legacy(path);
        legacy << R"({"version":5,"torrenting_enabled":false,"debrid_provider":"realdebrid","realdebrid_api_key":"fixture","torbox_api_key":"fixture","ultranx_enabled":true,"catalog_ultranx_only":true,"language":"pt-BR","max_active_downloads":2})";
    }
    assert(settings.load(error));
    const AppSettingsData migrated = settings.get();
    assert(migrated.torrentingEnabled);
    assert(!migrated.ultraNxEnabled && !migrated.catalogUltraNxOnly);
    assert(migrated.realdebridApiKey.empty() && migrated.torboxApiKey.empty());
    assert(migrated.language == "pt-BR" && migrated.maxActiveDownloads == 2);

    AppSettingsData attempted = migrated;
    attempted.torrentingEnabled = false;
    attempted.ultraNxEnabled = true;
    attempted.torrserverUrl = "http://localhost:8090";
    attempted.ultraNxAccessToken = "fixture";
    assert(settings.update(attempted, error));
    assert(settings.get().torrentingEnabled);
    assert(!settings.get().ultraNxEnabled);
    assert(settings.get().torrserverUrl.empty());
    assert(settings.get().ultraNxAccessToken.empty());
    AppSettings reopened(path, "");
    assert(reopened.load(error));
    assert(reopened.get().torrentingEnabled);

    AppSettingsData patch = reopened.get();
    assert(!applyCompanionSettingsPatch(patch, R"({"torrentingEnabled":false})", error));
    assert(!applyCompanionSettingsPatch(patch, R"({"debridProvider":"torbox"})", error));
    assert(!applyCompanionSettingsPatch(patch, R"({"torboxApiKey":"fixture"})", error));
    assert(!applyCompanionSettingsPatch(patch, R"({"ultraNxEnabled":true})", error));
    assert(applyCompanionSettingsPatch(patch, R"({"liveSeedingEnabled":false})", error));
    assert(!patch.liveSeedingEnabled);
    const std::string json = companionSettingsJson(patch);
    assert(json.find("\"torrentingEnabled\":true") != std::string::npos);
    assert(json.find("debridProvider") == std::string::npos);
    assert(json.find("ultraNxEnabled") == std::string::npos);
    assert(json.find("torboxConfigured") == std::string::npos);

    unlink(path.c_str());
    rmdir(directory);
    std::puts("test_direct_only_policy: ok");
}
