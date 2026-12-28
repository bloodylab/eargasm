// A distinct expandable token records ownership without copying the app or
// adding a batch interpreter between the terminal and the executable.
#include <wchar.h>
static int cli_environment(HKEY key,int op) {
    static const wchar_t variable[]=L"EargasmCliDirectory";
    static const wchar_t token[]=L"%EargasmCliDirectory%";
    wchar_t exe[MAX_PATH],value[MAX_PATH],path[32768];
    DWORD n=GetModuleFileNameW(NULL,exe,MAX_PATH);
    if (!n || n>=MAX_PATH) return -1;
    wchar_t *base=wcsrchr(exe,L'\\');
    if (!base || _wcsicmp(base+1,L"eargasm.exe")) return -1;
    *base=0;
    if (wcspbrk(exe,L";%")) return -1;
    DWORD size=sizeof path,type=REG_EXPAND_SZ;
    LONG result=RegQueryValueExW(key,L"Path",NULL,&type,(BYTE *)path,&size);
    if (result==ERROR_FILE_NOT_FOUND) path[0]=0;
    else if (result!=ERROR_SUCCESS || (type!=REG_EXPAND_SZ && type!=REG_SZ) ||
             size<2 || size%2 || path[size/2-1] || wcslen(path)+1!=size/2) return -1;
    if (type==REG_SZ && wcschr(path,L'%')) return -2;
    DWORD bytes=sizeof value,kind;
    result=RegQueryValueExW(key,variable,NULL,&kind,(BYTE *)value,&bytes);
    wchar_t *entry=wcsstr(path,token);
    size_t len=wcslen(path);
    if (result==ERROR_FILE_NOT_FOUND) {
        if (entry) return -2;
        if (op!=1) return 0;
        if (len+1+sizeof token/sizeof *token>32768) return -1;
        if (len) path[len++]=L';';
        memcpy(path+len,token,sizeof token);
        if (RegSetValueExW(key,variable,0,REG_SZ,(BYTE *)exe,(DWORD)((wcslen(exe)+1)*2))) return -1;
        if (!RegSetValueExW(key,L"Path",0,REG_EXPAND_SZ,(BYTE *)path,(DWORD)(len*2+sizeof token))) return 1;
        RegDeleteValueW(key,variable);
        return -1;
    }
    if (result || kind!=REG_SZ || bytes!=(wcslen(exe)+1)*2 || memcmp(value,exe,bytes) ||
        !entry || (entry!=path && entry[-1]!=L';')) return -2;
    wchar_t *after=entry+wcslen(token);
    if ((*after && *after!=L';') || wcsstr(after,token)) return -2;
    if (op!=2) return 1;
    // Remove just this path component. Preserve later installs and empty fields.
    if (*after) after++;
    else if (entry!=path) entry--;
    memmove(entry,after,(wcslen(after)+1)*sizeof *entry);
    if (RegSetValueExW(key,L"Path",0,REG_EXPAND_SZ,(BYTE *)path,(DWORD)((wcslen(path)+1)*2))) return -1;
    return RegDeleteValueW(key,variable) ? -1 : 0;
}
int eg_cli_install(int op) {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,L"Environment",0,KEY_QUERY_VALUE|(op ? KEY_SET_VALUE : 0),&key)) return -1;
    int result=cli_environment(key,op);
    RegCloseKey(key);
    if (op && result>=0)
        SendMessageTimeoutW(HWND_BROADCAST,WM_SETTINGCHANGE,0,(LPARAM)L"Environment",SMTO_ABORTIFHUNG,100,NULL);
    return result;
}
