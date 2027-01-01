# What signing in needs: the Microsoft application ID and QtKeychain, which keeps
# the sign-in in the operating system's credential store.

set(HOPPER_MICROSOFT_CLIENT_ID "" CACHE STRING "Microsoft application ID used to sign in; sign-in is off when empty")
set_source_files_properties(src/account/AccountManager.cpp PROPERTIES
    COMPILE_DEFINITIONS HOPPER_MICROSOFT_CLIENT_ID="${HOPPER_MICROSOFT_CLIENT_ID}"
)

include(FetchContent)
FetchContent_Declare(qtkeychain
    GIT_REPOSITORY https://github.com/frankosterfeld/qtkeychain.git
    GIT_TAG e86bc3cbb50b172be61ed857803a372412b6ad85 # 0.18.0
    # Names no folder, so that it is only downloaded here and added below
    SOURCE_SUBDIR added-by-hopper
)
FetchContent_MakeAvailable(qtkeychain)

# A function keeps these variables away from Hopper's own targets
function(hopper_add_keychain)
    set(BUILD_SHARED_LIBS OFF)
    set(BUILD_TRANSLATIONS OFF)
    set(BUILD_TESTING OFF)
    set(CMAKE_AUTOMOC OFF) # It runs moc itself

    # GNOME's keyring is only reachable through libsecret, which is loaded at run
    # time but needs its headers here. KWallet works over D-Bus without it.
    if(UNIX AND NOT APPLE)
        find_package(PkgConfig QUIET)
        if(PKG_CONFIG_FOUND)
            pkg_check_modules(HOPPER_LIBSECRET QUIET libsecret-1>=0.18.0)
        endif()
        if(HOPPER_LIBSECRET_FOUND)
            set(LIBSECRET_SUPPORT ON)
        else()
            set(LIBSECRET_SUPPORT OFF)
            message(WARNING "libsecret was not found, so this build can't save sign-ins on GNOME. Install libsecret-1-dev.")
        endif()
    endif()

    add_subdirectory(${qtkeychain_SOURCE_DIR} ${qtkeychain_BINARY_DIR} EXCLUDE_FROM_ALL)
endfunction()
hopper_add_keychain()
