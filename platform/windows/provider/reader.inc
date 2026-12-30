// SPDX-License-Identifier: MPL-2.0
template<class F> F named(HMODULE image, const char* name) noexcept {
    return std::bit_cast<F>(GetProcAddress(image, name));
}
struct Api {
    char** (*enumerate)(const char*);
    void (*release)(void*);
    int (*directory)(const char*);
    const char* (*origin)(const char*);
    int (*links)();
    int (*link)(const char*);
    File* (*open)(const char*);
    long long (*length)(File*);
    long long (*read)(File*,void*,unsigned long long);
    int (*close)(File*);
    bool resolve(HMODULE image) noexcept {
        enumerate = named<decltype(enumerate)>(image,"?PHYSFS_enumerateFiles@@YAPEAPEADPEBD@Z");
        release = named<decltype(release)>(image,"?PHYSFS_freeList@@YAXPEAX@Z");
        directory = named<decltype(directory)>(image,"?PHYSFS_isDirectory@@YAHPEBD@Z");
        origin = named<decltype(origin)>(image,"?PHYSFS_getRealDir@@YAPEBDPEBD@Z");
        links = named<decltype(links)>(image,"?PHYSFS_symbolicLinksPermitted@@YAHXZ");
        link = named<decltype(link)>(image,"?PHYSFS_isSymbolicLink@@YAHPEBD@Z");
        open = named<decltype(open)>(image,"?PHYSFS_openRead@@YAPEAUPHYSFS_File@@PEBD@Z");
        length = named<decltype(length)>(image,"?PHYSFS_fileLength@@YA_JPEAUPHYSFS_File@@@Z");
        read = named<decltype(read)>(image,"?PHYSFS_readBytes@@YA_JPEAUPHYSFS_File@@PEAX_K@Z");
        close = named<decltype(close)>(image,"?PHYSFS_close@@YAHPEAUPHYSFS_File@@@Z");
        return enumerate && release && directory && origin && links && link &&
               open && length && read && close;
    }
};
