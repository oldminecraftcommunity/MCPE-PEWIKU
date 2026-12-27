#include <chrono>
#include <csignal>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <thread>

#include "NinecraftApp.h"
#include "SharedConstants.h"
#include "client/User.h"
#include "locale/I18n.h"
#include "network/ServerSideNetworkHandler.h"
#include "platform/time.h"
#include "server/ArgumentsSettings.h"
#include "server/GameRulesFile.h"
#include "server/PropertiesFile.h"
#include "server/ServerFiles.h"
#include "server/ServerPlatform.h"
#include "server/ServerSettings.h"
#include "util/Common.h"
#include "world/level/Level.h"
#include "world/level/storage/LevelStorageSource.h"
#include "world/settings/NewWorld.h"
#include "world/settings/SavedWorld.h"

namespace {

// About two seconds
constexpr int UpdatesBetweenFileChecks = 100;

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
        print("server.settings.notSaved", {"server.properties"});
        return;
    }
}

ServerSettings getDefaults(const PropertiesFile& file, const ArgumentsSettings& arguments) {
    ServerSettings chosen;
    chosen.read(file.getAll());
    chosen.read(arguments.getServerSettings());
    return ServerSettings::getDefaults(arguments.getExternalPath() + '/' + chosen.levelDir);
}

// The lists that the owner fills by hand
void createLists(const std::string& folder) {
    for (const char* name : {"operators", "bans", "passwords"}) {
        const std::string path = folder + '/' + name + ".txt";
        if (!std::filesystem::exists(path))
            std::ofstream(path) << "# " << I18n::get(std::string("server.file.") + name) << '\n';
    }
}

// The world may be older than the files
void applyFiles(WorldSettings& world, const ServerSettings& settings, GameRulesFile& rulesFile) {
    if (world.getGameType() != settings.gameType) world.setGameType(settings.gameType);
    if (world.getDifficulty() != settings.difficulty) world.setDifficulty(settings.difficulty);
    if (!rulesFile.addMissing(world)) print("server.settings.notSaved", {"gamerules.properties"});
    printRejected(rulesFile.applyRules(world));
}

void printForgotten(const WorldSettings& world, const std::string& folder) {
    if (world.getRule(WorldRule::ServerPassword) && !world.hasPassword(HostPassword::Server))
        print("server.noServerPassword");
    if (!OperatorList(folder).isEmpty() && !world.hasPassword(HostPassword::Operator))
        print("server.noOperatorPassword");
}

// Runs until Ctrl+C
bool runServer(
    const ArgumentsSettings& arguments, const ServerSettings& settings, PropertiesFile& settingsFile,
    AppPlatform& platform
) {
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

    const std::string folder = arguments.getExternalPath();
    GameRulesFile rulesFile(folder + "/gamerules.properties");
    NewWorld newWorld;
    newWorld.seed = settings.seed;
    SavedWorld savedWorld(*server->getLevelSource(), settings.levelDir, settings.difficulty);
    applyFiles(savedWorld.canEdit() ? static_cast<WorldSettings&>(savedWorld) : newWorld, settings, rulesFile);

    const double startTime = getTimeS();
    server->selectLevel(settings.levelDir, settings.levelName, newWorld.getLevelSettings());
    print("server.levelGenerated", {std::to_string(getTimeS() - startTime)});
    server->level->saveLevelData();

    createLists(folder);
    const bool isHosting = server->hostMultiplayer(settings.port, settings.maxPlayers, folder);
    print(isHosting ? "server.started" : "server.portBusy", {std::to_string(settings.port)});
    // The first tick opens the world. The passwords have to be there before the first guest
    while (isHosting && !server->getWorldSettings())
        server->update();
    if (isHosting) {
        rulesFile.applyPasswords(*server->getWorldSettings());
        printForgotten(*server->getWorldSettings(), folder);
    }

    ServerFiles files(settingsFile, rulesFile);
    const auto updateFiles = [&] { printRejected(files.update(*server->getWorldSettings())); };
    for (int i = 1; isHosting && !server->wantToQuit(); ++i) {
        server->update();
        if (i % UpdatesBetweenFileChecks == 0) {
            updateFiles();
            static_cast<ServerSideNetworkHandler*>(server->netCallback)->reloadAccess();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }

    // At the next start the files win over the world
    if (isHosting) updateFiles();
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
    if (!runServer(commandLine, settings, file, platform)) return 1;
    // The world is saved
    print("server.stopped");
    return 0;
}
