#ifndef EG_ACCOUNTS_H
#define EG_ACCOUNTS_H
#include <stdatomic.h>
#include <stdint.h>
#include <string.h>

// The UI publishes complete records. Workers take a single coherent snapshot
// without touching the profile, prompting for access, or changing environ.
static atomic_flag eg_account_lock = ATOMIC_FLAG_INIT;
static struct { size_t size; unsigned char data[8192]; } eg_sessions[4];

uint64_t eg_account_session(uint64_t kind, int write_record, const void *input,
                            size_t len, void *out, size_t cap) {
    if (kind >= 4 || len > sizeof eg_sessions[0].data) return 0;
    while (atomic_flag_test_and_set_explicit(&eg_account_lock, memory_order_acquire)) {}
    size_t n = eg_sessions[kind].size;
    if (write_record) {
        volatile unsigned char *old = eg_sessions[kind].data;
        for (size_t i = 0; i < n; ++i) old[i] = 0;
        if (len) memcpy(eg_sessions[kind].data, input, len);
        eg_sessions[kind].size = len;
        n = len;
    } else if (n && n <= cap) {
        memcpy(out, eg_sessions[kind].data, n);
    } else n = 0;
    atomic_flag_clear_explicit(&eg_account_lock, memory_order_release);
    return n;
}

#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#include <Security/SecItem.h>
// Store the entire record so profile edits cannot redirect a saved key.
uint64_t eg_account_keychain(int op, const unsigned char *id_bytes, size_t id_len,
                             const unsigned char *input, size_t len, void *out, size_t cap) {
    CFStringRef name = CFStringCreateWithBytes(NULL,id_bytes,id_len,kCFStringEncodingUTF8,false);
    if (!name) return 0;
    const void *keys[] = { kSecClass, kSecAttrService, kSecAttrAccount };
    const void *values[] = { kSecClassGenericPassword, CFSTR("Eargasm"), name };
    CFMutableDictionaryRef query = CFDictionaryCreateMutable(NULL,0,
        &kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
    CFIndex result = 0;
    if (query) {
        for (int i=0; i<3; ++i) CFDictionarySetValue(query,keys[i],values[i]);
        if (op == 0) {
            CFDictionarySetValue(query,kSecReturnData,kCFBooleanTrue);
            CFTypeRef data = NULL;
            if (SecItemCopyMatching(query,&data) == errSecSuccess && data) {
                if (CFGetTypeID(data) == CFDataGetTypeID() && (size_t)CFDataGetLength(data) <= cap) {
                    result = CFDataGetLength(data);
                    memcpy(out,CFDataGetBytePtr(data),result);
                }
                CFRelease(data);
            }
        } else if (op == 1) {
            CFDataRef data = CFDataCreate(NULL,input,len);
            if (data) {
                const void *key = kSecValueData, *value = data;
                CFDictionaryRef change = CFDictionaryCreate(NULL,&key,&value,1,
                    &kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
                if (change) {
                    OSStatus status = SecItemUpdate(query,change);
                    if (status == errSecItemNotFound) {
                        CFDictionarySetValue(query,kSecValueData,data);
                        status = SecItemAdd(query,NULL);
                    }
                    result = status == errSecSuccess;
                    CFRelease(change);
                }
                CFRelease(data);
            }
        } else if (op == 2) {
            OSStatus status = SecItemDelete(query);
            result = status == errSecSuccess || status == errSecItemNotFound;
        }
        CFRelease(query);
    }
    CFRelease(name);
    return result;
}
#elif !defined(_WIN32)
uint64_t eg_account_keychain(int op, const unsigned char *key, size_t key_len,
                             const unsigned char *input, size_t len, void *out, size_t cap) {
    (void)op; (void)key; (void)key_len; (void)input; (void)len; (void)out; (void)cap;
    return 0;
}
#endif
#endif
