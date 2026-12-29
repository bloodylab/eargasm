// Resolve the bundled helper beside the running executable, never on PATH.
size_t eg_update_path(unsigned char *out,size_t capacity) {
#ifdef _WIN32
    wchar_t path[32768];
    const wchar_t helper[]=L"eargasm-update.exe";
    DWORD n=GetModuleFileNameW(NULL,path,32768);
    if (!n || n>=32768) return 0;
    wchar_t *base=wcsrchr(path,L'\\');
    if (!base || _wcsicmp(base+1,L"Eargasm.exe") ||
        (size_t)(base+1-path)+sizeof helper/sizeof *helper>32768) return 0;
    memcpy(base+1,helper,sizeof helper);
    DWORD flags=GetFileAttributesW(path);
    if (flags==INVALID_FILE_ATTRIBUTES || (flags&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))) return 0;
    if (!capacity || capacity>INT_MAX) return 0;
    int count=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,path,-1,(char *)out,(int)capacity,NULL,NULL);
    return count>0 ? (size_t)(count-1) : 0;
#else
    char path[PATH_MAX];
    if (cli_executable(path)) return 0;
    char *base=strrchr(path,'/');
    const char helper[]="eargasm-update";
    if (!base || (size_t)(base+1-path)+sizeof helper>sizeof path) return 0;
#ifdef __APPLE__
    const char suffix[]="/Eargasm.app/Contents/MacOS/Eargasm";
    size_t n=strlen(path);
    if (n<sizeof suffix-1 || strcmp(path+n-(sizeof suffix-1),suffix)) return 0;
#else
    if (strcmp(base+1,"eargasm")) return 0;
#endif
    memcpy(base+1,helper,sizeof helper);
    struct stat st;
    size_t len=strlen(path);
    if (len>=capacity || lstat(path,&st) || !S_ISREG(st.st_mode) || (st.st_mode&0022) ||
        (st.st_uid!=0 && st.st_uid!=geteuid()) || access(path,X_OK)) return 0;
    memcpy(out,path,len+1);
    return len;
#endif
}
