//---------------------------------------------------------------------------
// Filename: SecretStore_Platform.cpp
// Author: Charles Bassani
// Description: Native OS keychain backends for SecretStore (Windows
//              Credential Manager, macOS Security.framework, Linux
//              secret-tool)
//---------------------------------------------------------------------------
#include <QByteArray>
#include <QCryptographicHash>
#include <QStandardPaths>
#include <QString>
#include <string>

#if defined(Q_OS_WIN)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <wincred.h>
#elif defined(Q_OS_MACOS)
#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>
#elif defined(Q_OS_LINUX)
#include <QProcess>
#endif

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define SECRET_SERVICE_NAME "com.hopper.servermanager"
#define SECRET_TOOL_TIMEOUT_MS 5000

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    void sf_setError(QString* argp_error, const QString& arg_message)
    {
        if(argp_error) *argp_error = arg_message;
    }

    QString sf_scopedAccount(const QString& arg_key)
    {
        if(!QStandardPaths::isTestModeEnabled()) return arg_key;
        const QByteArray location = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation).toUtf8();
        const QString hash = QString::fromLatin1(
            QCryptographicHash::hash(location, QCryptographicHash::Sha256).toHex().left(12));
        return QStringLiteral("test/") + hash + QLatin1Char('/') + arg_key;
    }

#if defined(Q_OS_WIN)
    QString sf_targetName(const QString& arg_key)
    {
        const QString prefix = QStandardPaths::isTestModeEnabled()
                                   ? QStringLiteral("HopperTest/")
                                   : QStringLiteral("Hopper/");
        return prefix + sf_scopedAccount(arg_key);
    }

    QString sf_winError(DWORD arg_code)
    {
        return QStringLiteral("Windows Credential Manager error %1").arg(static_cast<qulonglong>(arg_code));
    }
#elif defined(Q_OS_MACOS)
    struct CfRef
    {
        CFTypeRef ref = nullptr;
        ~CfRef() { if(ref) CFRelease(ref); }
    };

    CFStringRef sf_cfString(const QString& arg_text)
    {
        const QByteArray utf8 = arg_text.toUtf8();
        return CFStringCreateWithBytes(kCFAllocatorDefault,
                                       reinterpret_cast<const UInt8*>(utf8.constData()),
                                       utf8.size(),
                                       kCFStringEncodingUTF8,
                                       false);
    }

    CFMutableDictionaryRef sf_baseQuery(const QString& arg_key)
    {
        CFMutableDictionaryRef query = CFDictionaryCreateMutable(kCFAllocatorDefault, 0,
                                                                 &kCFTypeDictionaryKeyCallBacks,
                                                                 &kCFTypeDictionaryValueCallBacks);
        CfRef service{sf_cfString(QStringLiteral(SECRET_SERVICE_NAME))};
        CfRef account{sf_cfString(sf_scopedAccount(arg_key))};
        CFDictionarySetValue(query, kSecClass, kSecClassGenericPassword);
        CFDictionarySetValue(query, kSecAttrService, service.ref);
        CFDictionarySetValue(query, kSecAttrAccount, account.ref);
        return query;
    }

    QString sf_osStatusError(OSStatus arg_status)
    {
        return QStringLiteral("macOS Keychain error %1").arg(static_cast<int>(arg_status));
    }
#elif defined(Q_OS_LINUX)
    QString sf_secretToolPath()
    {
        return QStandardPaths::findExecutable(QStringLiteral("secret-tool"));
    }

    bool sf_runSecretTool(const QStringList& arg_args,
                          const QByteArray& arg_stdin,
                          QByteArray& arg_stdout,
                          QByteArray& arg_stderr,
                          int& arg_exitCode,
                          QString* argp_error)
    {
        const QString tool = sf_secretToolPath();
        if(tool.isEmpty())
        {
            sf_setError(argp_error, QStringLiteral("OS keychain tool (secret-tool) is unavailable; refusing to store secrets in plain text."));
            return false;
        }

        QProcess process;
        process.setProgram(tool);
        process.setArguments(arg_args);
        process.start();
        if(!process.waitForStarted(SECRET_TOOL_TIMEOUT_MS))
        {
            sf_setError(argp_error, QStringLiteral("Couldn't start secret-tool: %1").arg(process.errorString()));
            return false;
        }

        if(!arg_stdin.isEmpty()) process.write(arg_stdin);
        process.closeWriteChannel();

        if(!process.waitForFinished(SECRET_TOOL_TIMEOUT_MS))
        {
            process.kill();
            process.waitForFinished(1000);
            sf_setError(argp_error, QStringLiteral("Timed out waiting for OS keychain (secret-tool)."));
            return false;
        }

        arg_stdout = process.readAllStandardOutput();
        arg_stderr = process.readAllStandardError();
        arg_exitCode = process.exitStatus() == QProcess::NormalExit ? process.exitCode() : -1;
        return true;
    }
#endif
}

//---------------------------------------------------------------------------
// Platform Entry Points
//---------------------------------------------------------------------------
namespace SecretStorePlatform
{
#if defined(Q_OS_WIN)
    bool read(const QString& arg_key, QString& arg_value, QString* argp_error)
    {
        arg_value.clear();
        const std::wstring target = sf_targetName(arg_key).toStdWString();
        PCREDENTIALW p_cred = nullptr;
        if(!CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &p_cred))
        {
            const DWORD err = GetLastError();
            if(err == ERROR_NOT_FOUND) return true;
            sf_setError(argp_error, sf_winError(err));
            return false;
        }

        if(p_cred && p_cred->CredentialBlob && p_cred->CredentialBlobSize > 0)
        {
            QByteArray raw(reinterpret_cast<const char*>(p_cred->CredentialBlob),
                           static_cast<qsizetype>(p_cred->CredentialBlobSize));
            arg_value = QString::fromUtf8(raw);
            raw.fill('\0');
        }
        if(p_cred) CredFree(p_cred);
        return true;
    }

    bool write(const QString& arg_key, const QString& arg_value, QString* argp_error)
    {
        QByteArray utf8 = arg_value.toUtf8();
        if(utf8.size() > static_cast<qsizetype>(CRED_MAX_CREDENTIAL_BLOB_SIZE))
        {
            utf8.fill('\0');
            sf_setError(argp_error, QStringLiteral("Secret is too large for Windows Credential Manager."));
            return false;
        }

        std::wstring target = sf_targetName(arg_key).toStdWString();
        std::wstring user = L"Hopper";

        CREDENTIALW cred{};
        cred.Type = CRED_TYPE_GENERIC;
        cred.TargetName = target.data();
        cred.UserName = user.data();
        cred.Persist = CRED_PERSIST_LOCAL_MACHINE;
        cred.CredentialBlobSize = static_cast<DWORD>(utf8.size());
        cred.CredentialBlob = reinterpret_cast<LPBYTE>(utf8.data());

        const BOOL ok = CredWriteW(&cred, 0);
        const DWORD err = ok ? ERROR_SUCCESS : GetLastError();
        utf8.fill('\0');
        if(!ok)
        {
            sf_setError(argp_error, sf_winError(err));
            return false;
        }
        return true;
    }

    bool remove(const QString& arg_key, QString* argp_error)
    {
        const std::wstring target = sf_targetName(arg_key).toStdWString();
        if(!CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0))
        {
            const DWORD err = GetLastError();
            if(err == ERROR_NOT_FOUND) return true;
            sf_setError(argp_error, sf_winError(err));
            return false;
        }
        return true;
    }

    bool isAvailable() { return true; }

#elif defined(Q_OS_MACOS)
    bool read(const QString& arg_key, QString& arg_value, QString* argp_error)
    {
        arg_value.clear();
        CfRef query{sf_baseQuery(arg_key)};
        auto dict = static_cast<CFMutableDictionaryRef>(const_cast<void*>(query.ref));
        CFDictionarySetValue(dict, kSecReturnData, kCFBooleanTrue);
        CFDictionarySetValue(dict, kSecMatchLimit, kSecMatchLimitOne);

        CFTypeRef result = nullptr;
        const OSStatus status = SecItemCopyMatching(dict, &result);
        CfRef resultGuard{result};
        if(status == errSecItemNotFound) return true;
        if(status != errSecSuccess)
        {
            sf_setError(argp_error, sf_osStatusError(status));
            return false;
        }

        if(result && CFGetTypeID(result) == CFDataGetTypeID())
        {
            const auto data = static_cast<CFDataRef>(result);
            QByteArray raw(reinterpret_cast<const char*>(CFDataGetBytePtr(data)),
                           static_cast<qsizetype>(CFDataGetLength(data)));
            arg_value = QString::fromUtf8(raw);
            raw.fill('\0');
        }
        return true;
    }

    bool write(const QString& arg_key, const QString& arg_value, QString* argp_error)
    {
        QByteArray utf8 = arg_value.toUtf8();
        CfRef data{CFDataCreate(kCFAllocatorDefault,
                                reinterpret_cast<const UInt8*>(utf8.constData()),
                                utf8.size())};
        utf8.fill('\0');

        CfRef query{sf_baseQuery(arg_key)};
        auto dict = static_cast<CFMutableDictionaryRef>(const_cast<void*>(query.ref));
        CFDictionarySetValue(dict, kSecValueData, data.ref);

        OSStatus status = SecItemAdd(dict, nullptr);
        if(status == errSecDuplicateItem)
        {
            CfRef matchQuery{sf_baseQuery(arg_key)};
            CfRef update{CFDictionaryCreateMutable(kCFAllocatorDefault, 0,
                                                   &kCFTypeDictionaryKeyCallBacks,
                                                   &kCFTypeDictionaryValueCallBacks)};
            auto updateDict = static_cast<CFMutableDictionaryRef>(const_cast<void*>(update.ref));
            CFDictionarySetValue(updateDict, kSecValueData, data.ref);
            status = SecItemUpdate(static_cast<CFDictionaryRef>(matchQuery.ref), updateDict);
        }

        if(status != errSecSuccess)
        {
            sf_setError(argp_error, sf_osStatusError(status));
            return false;
        }
        return true;
    }

    bool remove(const QString& arg_key, QString* argp_error)
    {
        CfRef query{sf_baseQuery(arg_key)};
        const OSStatus status = SecItemDelete(static_cast<CFDictionaryRef>(query.ref));
        if(status == errSecSuccess || status == errSecItemNotFound) return true;
        sf_setError(argp_error, sf_osStatusError(status));
        return false;
    }

    bool isAvailable() { return true; }

#elif defined(Q_OS_LINUX)
    bool read(const QString& arg_key, QString& arg_value, QString* argp_error)
    {
        arg_value.clear();
        QByteArray out;
        QByteArray err;
        int exitCode = -1;
        if(!sf_runSecretTool({QStringLiteral("lookup"),
                              QStringLiteral("service"), QStringLiteral(SECRET_SERVICE_NAME),
                              QStringLiteral("account"), sf_scopedAccount(arg_key)},
                             {}, out, err, exitCode, argp_error))
        {
            return false;
        }
        if(exitCode == 0)
        {
            while(out.endsWith('\n') || out.endsWith('\r')) out.chop(1);
            arg_value = QString::fromUtf8(out);
            out.fill('\0');
            return true;
        }
        if(exitCode == 1 && err.trimmed().isEmpty()) return true;
        sf_setError(argp_error, QStringLiteral("OS keychain read failed: %1").arg(QString::fromUtf8(err).trimmed()));
        return false;
    }

    bool write(const QString& arg_key, const QString& arg_value, QString* argp_error)
    {
        QByteArray utf8 = arg_value.toUtf8();
        QByteArray out;
        QByteArray err;
        int exitCode = -1;
        const bool started = sf_runSecretTool({QStringLiteral("store"),
                                               QStringLiteral("--label=Hopper Secret"),
                                               QStringLiteral("service"), QStringLiteral(SECRET_SERVICE_NAME),
                                               QStringLiteral("account"), sf_scopedAccount(arg_key)},
                                              utf8, out, err, exitCode, argp_error);
        utf8.fill('\0');
        if(!started) return false;
        if(exitCode != 0)
        {
            sf_setError(argp_error, QStringLiteral("OS keychain write failed: %1").arg(QString::fromUtf8(err).trimmed()));
            return false;
        }
        return true;
    }

    bool remove(const QString& arg_key, QString* argp_error)
    {
        QByteArray out;
        QByteArray err;
        int exitCode = -1;
        if(!sf_runSecretTool({QStringLiteral("clear"),
                              QStringLiteral("service"), QStringLiteral(SECRET_SERVICE_NAME),
                              QStringLiteral("account"), sf_scopedAccount(arg_key)},
                             {}, out, err, exitCode, argp_error))
        {
            return false;
        }
        if(exitCode == 0 || (exitCode == 1 && err.trimmed().isEmpty())) return true;
        sf_setError(argp_error, QStringLiteral("OS keychain delete failed: %1").arg(QString::fromUtf8(err).trimmed()));
        return false;
    }

    bool isAvailable() { return !sf_secretToolPath().isEmpty(); }

#else
    bool read(const QString&, QString& arg_value, QString* argp_error)
    {
        arg_value.clear();
        sf_setError(argp_error, QStringLiteral("No OS keychain backend is available on this platform."));
        return false;
    }

    bool write(const QString&, const QString&, QString* argp_error)
    {
        sf_setError(argp_error, QStringLiteral("No OS keychain backend is available on this platform; refusing to store secrets in plain text."));
        return false;
    }

    bool remove(const QString&, QString* argp_error)
    {
        sf_setError(argp_error, QStringLiteral("No OS keychain backend is available on this platform."));
        return false;
    }

    bool isAvailable() { return false; }
#endif
}
