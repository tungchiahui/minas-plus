#include <minas/storage/credential_store.hpp>
#include <minas/storage/device_repository.hpp>
#include <minas/storage/preferences.hpp>
#include <minas/storage_entities.hpp>

#include <QCoreApplication>
#include <QTemporaryDir>

#include <cstdlib>
#include <iostream>

namespace
{

auto require(const bool condition, const char* message) -> bool
{
    if (condition) {
        return true;
    }
    std::cerr << message << '\n';
    return false;
}

} // namespace

auto main(int argc, char* argv[]) -> int
{
    QCoreApplication application(argc, argv);
    QTemporaryDir temporary_directory;
    if (!require(temporary_directory.isValid(), "Could not create a temporary directory.")) {
        return EXIT_FAILURE;
    }

    const minas::Device device{"device-1", "测试设备"};
    const minas::Account account{"account-1", "device-1", "guest", "credential-ref-1"};
    const minas::Endpoint endpoint{"endpoint-1", "device-1", minas::EndpointProtocol::smb,
                                   "127.0.0.1", 445};
    const minas::Share share{"share-1", "device-1", "样本共享"};

    if (!require(minas::is_valid(device), "Device should be valid.") ||
        !require(minas::is_valid(account), "Account should be valid.") ||
        !require(minas::is_valid(endpoint), "Endpoint should be valid.") ||
        !require(minas::is_valid(share), "Share should be valid.") ||
        !require(!minas::is_valid(minas::Account{"", "device-1", "guest", "ref"}),
                 "An account without an ID should be invalid.") ||
        !require(!minas::endpoint_protocol_from_name("unknown").has_value(),
                 "Unknown protocols should be rejected.")) {
        return EXIT_FAILURE;
    }

    const auto preferences_path = temporary_directory.filePath(QStringLiteral("preferences.ini"));
    minas::storage::Preferences preferences(preferences_path);
    if (!require(preferences.interface_language() == QStringLiteral("zh_CN"),
                 "The default interface language should be Chinese.") ||
        !require(preferences.set_interface_language(QStringLiteral("en_US")),
                 "Could not persist the interface language.") ||
        !require(preferences.set_scale_factor(1.5), "Could not persist the scale factor.") ||
        !require(preferences.scale_factor() == 1.5, "The scale factor was not persisted.")) {
        return EXIT_FAILURE;
    }

    const auto database_path = temporary_directory.filePath(QStringLiteral("catalog.sqlite"));
    minas::storage::DeviceRepository repository(QStringLiteral("storage-test"));
    if (!require(repository.open(database_path), "Could not open the metadata database.") ||
        !require(repository.schema_version() ==
                     minas::storage::DeviceRepository::kCurrentSchemaVersion,
                 "The metadata schema was not migrated to the current version.") ||
        !require(repository.add(device), "Could not add the device.") ||
        !require(repository.add(account), "Could not add the account reference.") ||
        !require(repository.add(endpoint), "Could not add the endpoint.") ||
        !require(repository.add(share), "Could not add the share.") ||
        !require(repository.device_count() == 1, "The device count is incorrect.") ||
        !require(!repository.add(device), "Duplicate device IDs should be rejected.")) {
        return EXIT_FAILURE;
    }
    repository.close();

    if (!require(repository.open(database_path), "Could not reopen the metadata database.") ||
        !require(repository.device_count() == 1, "The migrated device was not retained.") ||
        !require(repository.devices().front().display_name == "测试设备",
                 "The device display name was not retained.")) {
        return EXIT_FAILURE;
    }

    minas::storage::SystemCredentialStore credential_store;
    QByteArray secret;
    QString error;
    if (!require(!credential_store.load(QString(), &secret, &error),
                 "An empty credential reference should be rejected.") ||
        !require(!error.isEmpty(), "Credential errors should be reported.")) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
