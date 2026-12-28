// Exercise the registry helper on a volatile, unique test key only.
#include <windows.h>
#include <assert.h>
#include <stdio.h>
#include "../host/windows/cli_install.h"

static void path_value(HKEY key,const wchar_t *value) {
    DWORD bytes=(DWORD)((wcslen(value)+1)*sizeof *value);
    assert(RegSetValueExW(key,L"Path",0,REG_EXPAND_SZ,(const BYTE *)value,bytes)==ERROR_SUCCESS);
}

int main(void) {
    wchar_t name[128],actual[256];
    HKEY key;
    DWORD disposition;
    swprintf(name,128,L"Software\\EargasmTest-%lu",GetCurrentProcessId());
    assert(RegCreateKeyExW(HKEY_CURRENT_USER,name,0,NULL,REG_OPTION_VOLATILE,
           KEY_QUERY_VALUE|KEY_SET_VALUE,NULL,&key,&disposition)==ERROR_SUCCESS);
    assert(disposition==REG_CREATED_NEW_KEY);
    const wchar_t *paths[]={L"before;%EargasmCliDirectory%;after",
                            L"%EargasmCliDirectory%;after",
                            L"before;%EargasmCliDirectory%;",
                            L"before;%EargasmCliDirectory%"};
    const wchar_t *expected[]={L"before;after",L"after",L"before;",L"before"};
    for (size_t i=0;i<sizeof paths/sizeof *paths;i++) {
        path_value(key,L"before");
        assert(cli_environment(key,1)==1);
        path_value(key,L"before;%EargasmCliDirectory%other");
        assert(cli_environment(key,2)==-2);
        path_value(key,paths[i]);
        assert(cli_environment(key,0)==1);
        assert(cli_environment(key,2)==0);
        DWORD bytes=sizeof actual;
        assert(RegQueryValueExW(key,L"Path",NULL,NULL,(BYTE *)actual,&bytes)==ERROR_SUCCESS);
        assert(!wcscmp(actual,expected[i]));
        assert(cli_environment(key,0)==0);
    }
    RegCloseKey(key);
    assert(RegDeleteKeyW(HKEY_CURRENT_USER,name)==ERROR_SUCCESS);
    puts("Windows CLI PATH checks passed");
    return 0;
}
