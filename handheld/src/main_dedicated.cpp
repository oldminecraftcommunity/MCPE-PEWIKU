#include <chrono>
#include <csignal>
#include <iomanip>
#include <iostream>
#include <memory>
#include <thread>

#include "NinecraftApp.h"
#include "SharedConstants.h"
#include "client/User.h"
#include "locale/I18n.h"
#include "platform/time.h"
#include "server/ArgumentsSettings.h"
#include "server/PropertiesFile.h"
#include "server/ServerPlatform.h"
#include "server/ServerSettings.h"
#include "util/Common.h"
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/storage/LevelStorageSource.h"
#include "world/settings/SavedWorld.h"

namespace {

App* g_app = nullptr;

void stopServer(int) {
    if (g_app) g_app->quit();
}

void print(const std::string& id, const std::vector<std::string>& args = {}) {
    std::cout << I18n::format(id, args) << std::endl;
}

void printRejected(const Properties& properties) {
    for (const Property& property : properties)
        print("server.setting.rejected", {property.name + '=' + property.value});
}

void printHelp(const ServerSettings& settings) {
    const auto printArgument = [](const std::string& name, const std::string& description) {
        std::cout << "  --" << std::left << std::setw(14) << name << description << '\n';
    };
    std::cout << "Pewiku Server " << Common::getGameVersionString() << "\n\n";
    for (const char* name : {"help", "externalpath", "cachepath", "serverkey"})
        printArgument(name, I18n::get(std::string("server.argument.") + name));
    std::cout << '\n';
    print("server.settings");
    for (const ServerSettings::Setting& setting : settings.getAll())
        printArgument(setting.property.name, setting.description + " [" + setting.property.value + ']');
}

void addMissing(PropertiesFile& file, const ServerSettings& settings) {
    for (const ServerSettings::Setting& setting : settings.getAll()) {
        if (file.has(setting.property.name) || file.append(setting.property, setting.description)) continue;
        print("server.settings.notSaved");
        return;
    }
}

ServerSettings getDefaults(const PropertiesFile& file, const ArgumentsSettings& arguments) {
    ServerSettings chosen;
    chosen.read(file.getAll());
    chosen.read(arguments.getServerSettings());
    return ServerSettings::getDefaults(arguments.getExternalPath() + '/' + chosen.levelDir);
}

// The world may be older than the settings
void applySettings(LevelStorageSource& worlds, const ServerSettings& settings) {
    SavedWorld world(worlds, settings.levelDir, settings.difficulty);
    if (world.getGameType() != settings.gameType) world.setGameType(settings.gameType);
    if (world.getDifficulty() != settings.difficulty) world.setDifficulty(settings.difficulty);
}

// Runs until Ctrl+C
bool runServer(const ArgumentsSettings& arguments, const ServerSettings& settings, AppPlatform& platform) {
    AppContext context;
    context.platform = &platform;

    const std::unique_ptr<NinecraftApp> server(new NinecraftApp());
    server->externalStoragePath = arguments.getExternalPath();
    server->externalCacheStoragePath = arguments.getCachePath();
    g_app = server.get();
    g_app->init(context);

    server->options.difficulty = settings.difficulty;
    server->options.upnp = settings.upnp;
    // The server lists show this name
    server->user->name = settings.levelName;

    applySettings(*server->getLevelSource(), settings);
    const double startTime = getTimeS();
    server->selectLevel(
        settings.levelDir, settings.levelName, LevelSettings(LevelSettings::parseSeed(settings.seed), settings.gameType)
    );
    print("server.levelGenerated", {std::to_string(getTimeS() - startTime)});
    server->level->saveLevelData();

    const bool isHosting = server->hostMultiplayer(settings.port, settings.maxPlayers, arguments.getExternalPath());
    print(isHosting ? "server.started" : "server.portBusy", {std::to_string(settings.port)});
    while (isHosting && !server->wantToQuit()) {
        server->update();
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }

    print("server.stopping");
    g_app = nullptr;
    return isHosting;
}

} // namespace

int main(int numArguments, char* arguments[]) {
    const ArgumentsSettings commandLine(numArguments, arguments);
    PropertiesFile file(commandLine.getExternalPath() + "/server.properties");
    ServerSettings settings = getDefaults(file, commandLine);
    const Properties rejectedLines = settings.read(file.getAll());
    // The arguments are only for this run, the file does not get them
    const ServerSettings fileSettings = settings;
    const Properties rejectedArguments = settings.read(commandLine.getServerSettings());

    ServerPlatform platform;
    I18n::loadLanguage(&platform, settings.language);
    std::string text;
    if (!I18n::get("server.started", text)) {
        // There is nothing to translate this with
        std::cerr << "data/lang/en_US.lang is missing or old\n";
        return 1;
    }
    printRejected(rejectedLines);
    printRejected(rejectedArguments);
    if (I18n::getCurrentLanguage().code != settings.language) printRejected({{"language", settings.language}});

    if (commandLine.getShowHelp()) {
        printHelp(settings);
        return 0;
    }
    addMissing(file, fileSettings);

    std::signal(SIGINT, stopServer);
    std::signal(SIGTERM, stopServer);
    if (!runServer(commandLine, settings, platform)) return 1;
    // The world is saved
    print("server.stopped");
    return 0;
}
