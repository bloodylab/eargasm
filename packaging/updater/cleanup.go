package main

import (
	"encoding/hex"
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"strconv"
	"strings"
	"time"
)

// Windows keeps the finalizer image locked while it runs. The new helper
// removes only that exact copy after exit. Never recursively delete a path
// supplied to the cleanup command.
func cleanupAfterExit(installed, temp string, self [32]byte) {
	if runtime.GOOS != "windows" {
		return
	}
	cmd := exec.Command(installed, "cleanup", filepath.Base(temp), hex.EncodeToString(self[:]))
	detach(cmd)
	if cmd.Start() == nil {
		_ = cmd.Process.Release()
	}
}

func cleanup(args []string) error {
	if len(args) != 2 || runtime.GOOS != "windows" {
		return errInstall
	}
	exe, err := os.Executable()
	if err != nil || !plainPath(exe) || filepath.Base(filepath.Dir(exe)) != "Eargasm-windows-x86_64" {
		return errInstall
	}
	return removeCopy(filepath.Dir(filepath.Dir(exe)), args[0], args[1])
}

func removeCopy(base, name, expected string) error {
	suffix, ok := strings.CutPrefix(name, portablePrefix)
	if _, err := strconv.ParseUint(suffix, 10, 32); !ok || err != nil {
		return errInstall
	}
	dir := filepath.Join(base, name)
	copyPath := filepath.Join(dir, "eargasm-update.exe")
	if !plainPath(copyPath) {
		return errInstall
	}
	digest, err := digestFile(copyPath)
	if err != nil || hex.EncodeToString(digest[:]) != expected {
		return errInstall
	}
	for attempt := 0; ; attempt++ {
		err = os.Remove(copyPath)
		if err == nil {
			return os.Remove(dir)
		}
		if !transientLock(err) || attempt >= 100 {
			return err
		}
		time.Sleep(100 * time.Millisecond)
	}
}
