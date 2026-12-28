// Operations are explicit so a stale Install button can never remove a launcher.
// 0 probes, 1 installs, 2 removes. Positive results describe an owned command.
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#include <sys/mount.h>
#endif

static int cli_executable(char *path) {
#ifdef __APPLE__
    char raw[PATH_MAX];
    uint32_t size=sizeof raw;
    if (_NSGetExecutablePath(raw,&size) || !realpath(raw,path)) return -1;
    struct statfs disk;
    if (statfs(path,&disk)) return -1;
    if (!strncmp(path,"/Volumes/",9) || strstr(path,"/AppTranslocation/") ||
        (disk.f_flags & MNT_RDONLY)) return -3;
#else
    ssize_t n=readlink("/proc/self/exe",path,PATH_MAX);
    if (n<=0 || n>=PATH_MAX) return -1;
    path[n]=0;
#endif
    return access(path,X_OK) ? -1 : 0;
}

static int cli_directory(int parent,const char *name,int create) {
    if (create && mkdirat(parent,name,0700) && errno!=EEXIST) return -1;
    int fd=openat(parent,name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
    if (fd<0) return -1;
    struct stat st;
    if (!fstat(fd,&st) && st.st_uid==geteuid() && !(st.st_mode&0022)) return fd;
    close(fd);
    errno=EPERM;
    return -1;
}

static int cli_private(int fd,struct stat *st) {
    return !fstat(fd,st) && S_ISREG(st->st_mode) && st->st_uid==geteuid() &&
        st->st_nlink==1 && !(st->st_mode&0022);
}

// Only undo an exact suffix. Never rewrite a profile or truncate later edits.
static int cli_profile(int home,const char *name,int install) {
    static const char block[]="\n# Eargasm CLI\ncase \":$PATH:\" in *\":$HOME/.local/bin:\"*) ;; *) export PATH=\"$PATH:$HOME/.local/bin\" ;; esac\n";
    char tail[sizeof block];
    size_t len=sizeof block-1;
    int fd=openat(home,name,O_RDWR|O_NONBLOCK|O_NOFOLLOW|O_CLOEXEC|
                  (install ? O_CREAT|O_APPEND : 0),0600);
    if (fd<0) return !install && errno==ENOENT;
    struct stat st;
    int ok=0;
    if (cli_private(fd,&st)) {
        off_t offset=st.st_size-(off_t)len;
        int present=offset>=0 && pread(fd,tail,len,offset)==(ssize_t)len && !memcmp(tail,block,len);
        if (install) {
            if (present) ok=2;
            else {
                ssize_t written=write(fd,block,len);
                ok=written==(ssize_t)len;
                if (!ok && written>0) {
                    struct stat after;
                    if (!fstat(fd,&after) && after.st_size==st.st_size+written)
                        (void)ftruncate(fd,st.st_size);
                }
            }
        } else if (present) {
            ok=!ftruncate(fd,offset);
        }
    }
    return close(fd) ? 0 : ok;
}

static int cli_in_path(const char *home) {
    const char *path=getenv("PATH");
    char bin[PATH_MAX];
    if (snprintf(bin,sizeof bin,"%s/.local/bin",home)>=(int)sizeof bin) return 0;
    while (path && *path) {
        size_t n=strcspn(path,":");
        size_t trimmed=n;
        while (trimmed && path[trimmed-1]=='/') trimmed--;
        if (trimmed==strlen(bin) && !memcmp(path,bin,trimmed)) return 1;
        char other[PATH_MAX];
        if (n && n<sizeof other-9) {
            memcpy(other,path,n);
            memcpy(other+n,"/eargasm",9);
            if (!access(other,X_OK)) return -1;
        }
        path=path[n] ? path+n+1 : NULL;
    }
    return 0;
}

static const char *cli_rc(void) {
    const char *shell=getenv("SHELL");
    struct passwd account,*result=NULL;
    char buffer[4096];
    if (!shell || !*shell) {
        if (getpwuid_r(geteuid(),&account,buffer,sizeof buffer,&result) || !result) return NULL;
        shell=account.pw_shell;
    }
    const char *base=strrchr(shell,'/');
    if (base && !strcmp(base,"/zsh") && !getenv("ZDOTDIR")) return ".zshrc";
    if (base && !strcmp(base,"/bash")) return ".bashrc";
    return NULL;
}

static int cli_launcher(int home,int bin,const char *exe,int op,int on_path) {
    // The Linux desktop installer uses this link for its Exec entry. Its
    // lifecycle is independent from launchers created by this settings row.
    char link[PATH_MAX];
    ssize_t size=readlinkat(bin,"eargasm",link,sizeof link);
    if (size>0 && (size_t)size==strlen(exe) && !memcmp(link,exe,(size_t)size))
        return 4;
    // Quote every apostrophe in the absolute target. No shell is run by the UI.
    char target[4*PATH_MAX+1],*out=target;
    for (;*exe;exe++) {
        if (*exe=='\'') { memcpy(out,"'\\''",4); out+=4; }
        else *out++=*exe;
    }
    *out=0;
    static const char format[]="#!/bin/sh\n# Eargasm CLI v1 %s\nexec '%s' \"$@\"\n";
    const char *profiles[]={"",".zshrc",".bashrc"};
    const char *rc=on_path ? NULL : cli_rc();
    int fd=openat(bin,"eargasm",O_RDONLY|O_NONBLOCK|O_NOFOLLOW|O_CLOEXEC);
    int missing=fd<0 && errno==ENOENT;
    if (missing && on_path<0) return -5;
    if (missing && op!=1) return 0;
    if (fd<0 && !missing) return -2;
    struct stat st;
    char actual[sizeof target+100],script[sizeof actual];
    ssize_t bytes=-1;
    if (!missing) {
        if (cli_private(fd,&st) && st.st_size<(off_t)sizeof actual) {
            bytes=read(fd,actual,sizeof actual);
            if (bytes!=st.st_size) bytes=-1;
        }
        close(fd);
        if (bytes<=0) return -2;
    }
    for (size_t i=0;i<3;i++) {
        const char *profile=profiles[i];
        int n=snprintf(script,sizeof script,format,profile,target);
        if (missing) {
            if (strcmp(profile,rc ? rc : "")) continue;
            fd=openat(bin,"eargasm",O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0700);
            if (fd<0) return errno==EEXIST ? -2 : -1;
            int updated=rc ? cli_profile(home,rc,1) : on_path;
            if (rc && updated!=1)
                n=snprintf(script,sizeof script,format,"",target);
            int ok=write(fd,script,n)==n;
            if (close(fd) || !ok) return -1;
            return updated ? 1 : 2;
        }
        if (bytes!=n || memcmp(script,actual,n)) continue;
        if (op!=2) return on_path<0 ? 3 : (on_path || i ? 1 : 2);
        struct stat now;
        if (fstatat(bin,"eargasm",&now,AT_SYMLINK_NOFOLLOW) ||
            st.st_dev!=now.st_dev || st.st_ino!=now.st_ino || unlinkat(bin,"eargasm",0)) return -1;
        return i && !cli_profile(home,profile,0) ? -4 : 0;
    }
    return -2;
}

int eg_cli_install(int op) {
    char exe[PATH_MAX];
    int status=cli_executable(exe);
    if (status) return status;
    const char *dir=getenv("HOME");
    if (!dir || dir[0]!='/' || !dir[1] || strpbrk(dir,":\n")) return -1;
    int home=cli_directory(AT_FDCWD,dir,0);
    if (home<0) return -1;
    int local=cli_directory(home,".local",op==1);
    int bin=local<0 ? -1 : cli_directory(local,"bin",op==1);
    int result=bin<0 ? (op!=1 && errno==ENOENT ? 0 : -1) :
        cli_launcher(home,bin,exe,op,cli_in_path(dir));
    if (bin>=0) close(bin);
    if (local>=0) close(local);
    close(home);
    return result;
}
