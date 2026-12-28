#ifndef EG_WINDOWS_ACCOUNTS_H
#define EG_WINDOWS_ACCOUNTS_H
#include <wincred.h>

// Included from the Windows text translation unit, which already imports the
// Windows SDK without raylib's conflicting graphics declarations.
uint64_t eg_account_keychain(int op, const unsigned char *key, size_t key_len,
                             const unsigned char *input, size_t len, void *out, size_t cap) {
    WCHAR target[80] = L"Eargasm/";
    if (key_len != 64) return 0;
    for (size_t i=0; i<key_len; ++i) target[8+i] = key[i];
    if (op == 0) {
        PCREDENTIALW item = NULL;
        if (!CredReadW(target,CRED_TYPE_GENERIC,0,&item)) return 0;
        size_t n = item->CredentialBlobSize;
        if (n && n <= cap) memcpy(out,item->CredentialBlob,n);
        else n = 0;
        CredFree(item);
        return n;
    }
    if (op == 1) {
        if (!len || len > CRED_MAX_CREDENTIAL_BLOB_SIZE) return 0;
        CREDENTIALW item = {0};
        item.Type = CRED_TYPE_GENERIC;
        item.TargetName = target;
        item.UserName = L"Eargasm";
        item.Persist = CRED_PERSIST_LOCAL_MACHINE;
        item.CredentialBlob = (LPBYTE)input;
        item.CredentialBlobSize = (DWORD)len;
        return CredWriteW(&item,0) != 0;
    }
    if (op == 2) return CredDeleteW(target,CRED_TYPE_GENERIC,0) || GetLastError() == ERROR_NOT_FOUND;
    return 0;
}
#endif
