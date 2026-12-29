package main

import (
	"crypto/sha256"
	"encoding/base64"
	"encoding/hex"
	"encoding/json"
	"errors"
	"io"
	"io/fs"
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"strconv"
	"strings"
	"time"
)

var resources string // base64 JSON from scripts/update-inventory.cjs

const (
	portablePrefix = ".eargasm-update-"
	managedPrefix  = ".eargasm-managed-"
)

func (l layout) destination(base string) (string, error) {
	if !filepath.IsAbs(base) {
		return "", errInstall
	}
	if l.managed {
		home, err := os.UserHomeDir()
		if err != nil {
			return "", err
		}
		data := os.Getenv("XDG_DATA_HOME")
		if data == "" {
			data = filepath.Join(home, ".local", "share")
		}
		if l.app != "eargasm" || !filepath.IsAbs(data) || base != filepath.Clean(data) {
			return "", errInstall
		}
		return filepath.Join(base, "eargasm"), nil
	}
	return filepath.Join(base, l.folder), nil
}

func plainPath(path string) bool {
	resolved, err := filepath.EvalSymlinks(path)
	return err == nil && resolved == path
}

func readLimited(path string, limit int64) ([]byte, error) {
	st, err := os.Lstat(path)
	if err != nil || !st.Mode().IsRegular() || st.Size() > limit {
		return nil, errInstall
	}
	f, err := os.Open(path)
	if err != nil {
		return nil, err
	}
	defer f.Close()
	return io.ReadAll(io.LimitReader(f, limit+1))
}

func install(archive string, parentPID int) error {
	l, err := packageLayout(runtime.GOOS, runtime.GOARCH)
	if err != nil {
		return err
	}
	exe, err := os.Executable()
	if err != nil || !plainPath(exe) || parentPID <= 1 || parentPID != os.Getppid() {
		return errInstall
	}
	root := exe
	for range strings.SplitSeq(l.helper, "/") {
		root = filepath.Dir(root)
	}
	l.managed = filepath.Base(root) == "eargasm"
	dest, err := l.destination(filepath.Dir(root))
	if err != nil || root != dest || exe != filepath.Join(dest, l.helper) {
		return errInstall
	}
	prefix := portablePrefix
	if l.managed {
		prefix = managedPrefix
	}
	temp, err := os.MkdirTemp(filepath.Dir(dest), prefix)
	if err != nil {
		return err
	}
	defer os.RemoveAll(temp)
	for _, name := range []string{"updates.json", "updates.sig", filepath.Base(exe)} {
		src := filepath.Join(filepath.Dir(archive), name)
		if name == filepath.Base(exe) {
			src = exe
		}
		data, err := readLimited(src, 64<<20)
		if err != nil {
			return err
		}
		if err := os.WriteFile(filepath.Join(temp, name), data, 0700); err != nil {
			return err
		}
	}
	f, err := os.Open(archive)
	if err != nil {
		return err
	}
	defer f.Close()
	reader, writer, err := os.Pipe()
	if err != nil {
		return err
	}
	defer reader.Close()
	cmd := exec.Command(filepath.Join(temp, filepath.Base(exe)), "finalize", strconv.Itoa(parentPID))
	cmd.Dir, cmd.Stdin, cmd.Stdout = filepath.Dir(dest), f, writer
	detach(cmd)
	err = cmd.Start()
	writer.Close()
	if err != nil {
		return err
	}
	// The child acknowledges only after signature verification and staging.
	ready := make(chan bool, 1)
	go func() {
		var b [1]byte
		_, err := io.ReadFull(reader, b[:])
		ready <- err == nil && b[0] == 1
	}()
	select {
	case ok := <-ready:
		if ok {
			return cmd.Process.Release()
		}
	case <-time.After(45 * time.Second):
	}
	cmd.Process.Kill()
	cmd.Wait()
	return errInstall
}

func digestFile(path string) ([32]byte, error) {
	var sum [32]byte
	f, err := os.Open(path)
	if err != nil {
		return sum, err
	}
	defer f.Close()
	hash := sha256.New()
	if _, err := io.Copy(hash, f); err != nil {
		return sum, err
	}
	hash.Sum(sum[:0])
	return sum, nil
}

// No caller-supplied paths. The temporary helper may update only a sibling
// whose installed helper matches itself, using a fresh signed release.
func finalize(args []string) error {
	if len(args) != 1 {
		return errInstall
	}
	pid, err := strconv.ParseInt(args[0], 10, 32)
	helperPID := os.Getppid()
	if err != nil || pid <= 1 || helperPID <= 1 || int(pid) == helperPID {
		return errInstall
	}
	l, err := packageLayout(runtime.GOOS, runtime.GOARCH)
	if err != nil {
		return err
	}
	exe, err := os.Executable()
	if err != nil || !plainPath(exe) || filepath.Base(exe) != filepath.Base(l.helper) {
		return errInstall
	}
	temp := filepath.Dir(exe)
	l.managed = strings.HasPrefix(filepath.Base(temp), managedPrefix)
	if !l.managed && !strings.HasPrefix(filepath.Base(temp), portablePrefix) {
		return errInstall
	}
	base := filepath.Dir(temp)
	dest, err := l.destination(base)
	if err != nil || !plainPath(dest) {
		return errInstall
	}
	manifest, err := readLimited(filepath.Join(temp, "updates.json"), 16<<10)
	if err != nil {
		return err
	}
	signature, err := readLimited(filepath.Join(temp, "updates.sig"), 64)
	if err != nil {
		return err
	}
	expected, err := signedArchiveDigest(manifest, signature)
	if err != nil {
		return err
	}
	data, err := io.ReadAll(io.LimitReader(os.Stdin, (256<<20)+1))
	os.Stdin.Close() // Release the download before the original helper removes it.
	if err != nil || len(data) > 256<<20 || sha256.Sum256(data) != expected {
		return errInstall
	}
	self, err := digestFile(exe)
	if err != nil {
		return err
	}
	stage, err := os.MkdirTemp(base, ".eargasm-stage-")
	if err != nil {
		return err
	}
	next := filepath.Join(stage, "new")
	old := filepath.Join(stage, "previous")
	defer func() {
		// Never delete a backup left behind by a failed rollback.
		if _, err := os.Lstat(old); errors.Is(err, fs.ErrNotExist) {
			os.RemoveAll(stage)
		}
	}()
	if err := os.Mkdir(next, 0755); err != nil {
		return err
	}
	if err := l.extract(data, next); err != nil {
		return err
	}
	original, err := os.Lstat(dest)
	if err != nil {
		return err
	}
	check := func() (bool, error) {
		current, err := os.Lstat(dest)
		if err != nil || !os.SameFile(original, current) || !plainPath(dest) {
			return false, errInstall
		}
		return l.compatible(dest, self)
	}
	if _, err := check(); err != nil {
		return err
	}
	if _, err := os.Stdout.Write([]byte{1}); err != nil {
		return err
	}
	os.Stdout.Close()
	deadline := time.Now().Add(60 * time.Second)
	for !exited(helperPID) || !exited(int(pid)) {
		if time.Now().After(deadline) {
			return errInstall
		}
		time.Sleep(100 * time.Millisecond)
	}
	keep, err := check()
	if err != nil {
		return err
	}
	if err := swapInstall(dest, next, old, func() error {
		app := exec.Command(filepath.Join(dest, l.app))
		app.Dir = filepath.Dir(app.Path)
		if err := app.Start(); err != nil {
			return err
		}
		return app.Process.Release()
	}); err != nil {
		return err
	}
	cleanupAfterExit(filepath.Join(dest, l.helper), temp, self)
	if !keep {
		return os.RemoveAll(old)
	}
	return nil
}

// Reject unknown paths and links. Keep changed resource files recoverable
// even when their names happen to match files in the new release.
func (l layout) compatible(dest string, self [32]byte) (bool, error) {
	root, err := os.Lstat(dest)
	if err != nil || !root.IsDir() || root.Mode().Perm()&0222 == 0 {
		return false, errInstall
	}
	raw, err := base64.StdEncoding.DecodeString(resources)
	var owned map[string]string
	if err != nil || json.Unmarshal(raw, &owned) != nil || len(owned) == 0 {
		return false, errInstall
	}
	keep := false
	foundHelper := false
	err = filepath.WalkDir(dest, func(path string, d fs.DirEntry, err error) error {
		if err != nil {
			return err
		}
		rel, err := filepath.Rel(dest, path)
		if err != nil {
			return err
		}
		name := filepath.ToSlash(rel)
		if d.IsDir() {
			if name == "." {
				return nil
			}
			for file := range owned {
				if strings.HasPrefix(file, name+"/") {
					return nil
				}
			}
			if l.folder == "Eargasm.app" && (name == "Contents/MacOS" || name == "Contents/_CodeSignature") {
				return nil
			}
			return errInstall
		}
		if !d.Type().IsRegular() {
			return errInstall
		}
		if name == l.app || (l.managed && name == ".eargasm-install") ||
			(l.folder == "Eargasm.app" && (name == "Contents/Info.plist" || name == "Contents/_CodeSignature/CodeResources" || d.Name() == ".DS_Store")) {
			return nil
		}
		before, err := digestFile(path)
		if err != nil {
			return err
		}
		if name == l.helper {
			if before != self {
				return errInstall
			}
			foundHelper = true
			return nil
		}
		expected, known := owned[name]
		if !known {
			return errInstall
		}
		keep = keep || hex.EncodeToString(before[:]) != expected
		return nil
	})
	if err != nil {
		return false, err
	}
	if !foundHelper {
		return false, errInstall
	}
	return keep, l.validate(dest)
}

func swapInstall(dest, next, old string, launch func() error) error {
	if _, err := os.Lstat(old); !errors.Is(err, fs.ErrNotExist) {
		return errInstall
	}
	if err := renameInstall(dest, old); err != nil {
		return err
	}
	if err := renameInstall(next, dest); err != nil {
		return errors.Join(err, renameInstall(old, dest))
	}
	if err := launch(); err != nil {
		if move := renameInstall(dest, next); move != nil {
			return errors.Join(err, move)
		}
		return errors.Join(err, renameInstall(old, dest))
	}
	return nil
}

// Indexing and antivirus scans can briefly hold handles after process exit.
func renameInstall(from, to string) error {
	for attempt := 0; ; attempt++ {
		err := os.Rename(from, to)
		if err == nil || runtime.GOOS != "windows" || attempt >= 20 || !transientLock(err) {
			return err
		}
		time.Sleep(100 * time.Millisecond)
	}
}
