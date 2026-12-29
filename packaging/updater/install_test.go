package main

import (
	"archive/tar"
	"archive/zip"
	"bytes"
	"compress/gzip"
	"crypto/ed25519"
	"crypto/sha256"
	"encoding/base64"
	"encoding/json"
	"errors"
	"fmt"
	"io/fs"
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"strings"
	"testing"
	"time"

	"github.com/bloodylab/eargasm/packaging/updater/internal/release"
)

func fixtureResources(l layout) string {
	files := map[string]string{}
	for name, b := range map[string][]byte{l.assets + "/body.ttf": {2}, l.assets + "/eargasm.png": {1}, l.assets + "/removed.fs": []byte("old shader"), "eargasm.desktop": []byte("desktop"), "install": []byte("installer")} {
		files[name] = fmt.Sprintf("%x", sha256.Sum256(b))
	}
	raw, _ := json.Marshal(files)
	return base64.StdEncoding.EncodeToString(raw)
}

func mustInstall(t *testing.T, err error) {
	t.Helper()
	if err != nil {
		t.Fatal(err)
	}
}

func packageFixture(t *testing.T, l layout, app, helper []byte, extra string) []byte {
	t.Helper()
	content := map[string][]byte{l.app: app, l.helper: helper, l.assets + "/eargasm.png": {1}, l.assets + "/body.ttf": {2}}
	if l.app == "eargasm" {
		content["install"] = []byte("installer")
		content["eargasm.desktop"] = []byte("desktop")
	}
	if l.folder == "Eargasm.app" {
		content["Contents/Info.plist"] = []byte("plist")
		content["Contents/_CodeSignature/CodeResources"] = []byte("signature")
	}
	if extra != "" {
		content[extra] = []byte("extra")
	}
	var buf bytes.Buffer
	if l.app == "eargasm" {
		gz := gzip.NewWriter(&buf)
		tw := tar.NewWriter(gz)
		for path, data := range content {
			h := tar.Header{Name: l.folder + "/" + path, Mode: 0644, Size: int64(len(data))}
			if path == "link" {
				h.Typeflag = tar.TypeSymlink
				h.Linkname = "outside"
				h.Size = 0
				data = nil
			}
			mustInstall(t, tw.WriteHeader(&h))
			_, err := tw.Write(data)
			mustInstall(t, err)
		}
		mustInstall(t, tw.Close())
		mustInstall(t, gz.Close())
	} else {
		zw := zip.NewWriter(&buf)
		for path, data := range content {
			name := l.folder + "/" + path
			if strings.HasSuffix(l.app, ".exe") {
				name = strings.ReplaceAll(name, "/", "\\")
			}
			h := zip.FileHeader{Name: name}
			if path == "link" {
				h.SetMode(fs.ModeSymlink | 0777)
			}
			w, err := zw.CreateHeader(&h)
			mustInstall(t, err)
			_, err = w.Write(data)
			mustInstall(t, err)
		}
		mustInstall(t, zw.Close())
	}
	return buf.Bytes()
}

func TestInstallLayouts(t *testing.T) {
	for _, platform := range []string{"linux", "windows", "darwin"} {
		arch := "amd64"
		if platform == "darwin" {
			arch = "arm64"
		}
		l, err := packageLayout(platform, arch)
		mustInstall(t, err)
		helper := []byte("helper")
		good := packageFixture(t, l, []byte("app"), helper, "")
		old, next := t.TempDir(), t.TempDir()
		mustInstall(t, l.extract(good, old))
		mustInstall(t, l.extract(good, next))
		resources = fixtureResources(l)
		mustInstall(t, os.WriteFile(filepath.Join(old, l.assets, "removed.fs"), []byte("old shader"), 0644))
		mustInstall(t, os.WriteFile(filepath.Join(next, l.assets, "body.ttf"), []byte("new font"), 0644))
		if l.folder == "Eargasm.app" {
			mustInstall(t, os.WriteFile(filepath.Join(old, ".DS_Store"), []byte("metadata"), 0644))
		}
		check := func() (bool, error) { return l.compatible(old, sha256.Sum256(helper)) }
		if keep, err := check(); err != nil || keep {
			t.Fatal(platform, err)
		}
		if _, err := l.compatible(old, [32]byte{}); err == nil {
			t.Fatal("unrelated helper accepted")
		}
		if runtime.GOOS != "windows" {
			mustInstall(t, os.Chmod(old, 0555))
			if _, err := check(); err == nil {
				t.Fatal("read-only install accepted")
			}
			mustInstall(t, os.Chmod(old, 0755))
			link := filepath.Join(old, l.assets, "body.ttf")
			mustInstall(t, os.Remove(link))
			mustInstall(t, os.Symlink(filepath.Join(next, l.assets, "body.ttf"), link))
			if _, err := check(); err == nil {
				t.Fatal("symlink accepted")
			}
			mustInstall(t, os.Remove(link))
		}
		mustInstall(t, os.WriteFile(filepath.Join(old, l.assets, "body.ttf"), []byte("modified"), 0644))
		if keep, err := check(); err != nil || !keep {
			t.Fatal("modified asset discarded", err)
		}
		mustInstall(t, os.WriteFile(filepath.Join(old, "user.txt"), []byte("user"), 0644))
		if _, err := check(); err == nil {
			t.Fatal("unrelated file accepted")
		}
		for _, extra := range []string{"../outside", "link", "a/../../escape"} {
			if l.extract(packageFixture(t, l, []byte("app"), helper, extra), t.TempDir()) == nil {
				t.Fatal(platform, extra)
			}
		}
		if l.extract(packageFixture(t, l, nil, helper, ""), t.TempDir()) == nil {
			t.Fatal("empty app accepted")
		}
		if platform == "linux" {
			l.managed = true
			dest := t.TempDir()
			t.Setenv("XDG_DATA_HOME", dest+string(filepath.Separator))
			_, err := l.destination(dest)
			mustInstall(t, err)
			if _, err := l.destination(t.TempDir()); err == nil {
				t.Fatal("unrelated data root")
			}
			mustInstall(t, l.extract(good, dest))
			if _, err := os.Stat(filepath.Join(dest, "install")); !errors.Is(err, fs.ErrNotExist) {
				t.Fatal(err)
			}
			mustInstall(t, os.Remove(filepath.Join(dest, ".eargasm-install")))
			if l.validate(dest) == nil {
				t.Fatal("missing install marker accepted")
			}
		}
	}
	for _, args := range [][]string{nil, {"-1"}, {"1"}, {"2", "/tmp/dest"}, {"12345"}} {
		if finalize(args) == nil {
			t.Fatal("accepted external invocation")
		}
	}
}

func TestInstallSwap(t *testing.T) {
	for _, scenario := range []string{"missing", "launch", "success", "occupied"} {
		base := t.TempDir()
		dest, next, old := filepath.Join(base, "dest"), filepath.Join(base, "next"), filepath.Join(base, "old")
		mustInstall(t, os.Mkdir(dest, 0755))
		mustInstall(t, os.WriteFile(filepath.Join(dest, "original"), []byte("old"), 0644))
		if scenario != "missing" {
			mustInstall(t, os.Mkdir(next, 0755))
		}
		if scenario == "occupied" {
			mustInstall(t, os.Mkdir(old, 0755))
		}
		launched := false
		err := swapInstall(dest, next, old, func() error {
			launched = true
			if scenario == "launch" {
				return errors.New("launch failed")
			}
			return nil
		})
		if (err == nil) != (scenario == "success") || launched != (scenario == "success" || scenario == "launch") {
			t.Fatal(scenario, err)
		}
		if scenario == "success" {
			dest = old
		}
		data, err := os.ReadFile(filepath.Join(dest, "original"))
		mustInstall(t, err)
		if string(data) != "old" {
			t.Fatal(scenario)
		}
	}
}

// Reuse the test binary as a disposable app, helper and detached finalizer.
// Only test processes use this synthetic verification key.
func TestMain(m *testing.M) {
	if key := os.Getenv("EARGASM_FIXTURE_KEY"); key != "" {
		publicKey, version = key, "1.2.9"
		l, _ := packageLayout(runtime.GOOS, runtime.GOARCH)
		resources = fixtureResources(l)
		var err error
		switch {
		case len(os.Args) == 1:
			err = os.WriteFile("relaunched", []byte("ok"), 0600)
		case os.Args[1] == "parent":
			cmd := exec.Command(os.Args[2], "apply", os.Args[3])
			cmd.Stderr = os.Stderr
			err = cmd.Run()
		case os.Args[1] == "apply":
			err = install(os.Args[2], os.Getppid())
		case os.Args[1] == "cleanup":
			err = cleanup(os.Args[2:])
		case os.Args[1] == "finalize":
			err = finalize(os.Args[2:])
		default:
			os.Exit(2)
		}
		if err != nil {
			fmt.Fprintln(os.Stderr, err)
			os.Exit(1)
		}
		os.Exit(0)
	}
	os.Exit(m.Run())
}

func TestDetachedInstall(t *testing.T) {
	l, err := packageLayout(runtime.GOOS, runtime.GOARCH)
	if err != nil {
		t.Skip("unsupported platform")
	}
	base, err := filepath.EvalSymlinks(t.TempDir())
	mustInstall(t, err)
	exe, err := os.Executable()
	mustInstall(t, err)
	binary, err := os.ReadFile(exe)
	mustInstall(t, err)
	dest := filepath.Join(base, l.folder)
	mustInstall(t, l.extract(packageFixture(t, l, []byte("old"), binary, ""), dest))
	data := packageFixture(t, l, binary, binary, "")
	files, key := fixture(t, "1.3.0")
	var manifest release.Manifest
	mustInstall(t, json.Unmarshal(files[latest+"updates.json"], &manifest))
	manifest.Assets[archiveName] = release.Asset{Size: int64(len(data)), SHA256: fmt.Sprintf("%x", sha256.Sum256(data))}
	doc, err := json.Marshal(manifest)
	mustInstall(t, err)
	mustInstall(t, os.WriteFile(filepath.Join(base, "updates.json"), doc, 0600))
	mustInstall(t, os.WriteFile(filepath.Join(base, "updates.sig"), ed25519.Sign(key, doc), 0600))
	archive := filepath.Join(base, archiveName)
	helper := filepath.Join(dest, l.helper)
	runParent := func() error {
		cmd := exec.CommandContext(t.Context(), exe, "parent", helper, archive)
		cmd.Env = append(os.Environ(), "EARGASM_FIXTURE_KEY="+publicKey)
		return cmd.Run()
	}
	mustInstall(t, os.WriteFile(archive, []byte("tampered"), 0600))
	if runParent() == nil {
		t.Fatal("accepted altered archive")
	}
	mustInstall(t, os.WriteFile(archive, data, 0600))
	mustInstall(t, runParent())
	marker := filepath.Join(filepath.Dir(helper), "relaunched")
	deadline := time.Now().Add(10 * time.Second)
	for time.Now().Before(deadline) {
		if b, err := os.ReadFile(marker); err == nil && string(b) == "ok" {
			leftovers, err := filepath.Glob(filepath.Join(base, ".eargasm-*"))
			mustInstall(t, err)
			if len(leftovers) == 0 {
				return
			}
		}
		time.Sleep(50 * time.Millisecond)
	}
	t.Fatal("app did not relaunch or left temporary files")
}

func TestRemoveCopy(t *testing.T) {
	base, err := filepath.EvalSymlinks(t.TempDir())
	mustInstall(t, err)
	name := portablePrefix + "123"
	dir := filepath.Join(base, name)
	mustInstall(t, os.Mkdir(dir, 0700))
	data := []byte("helper")
	mustInstall(t, os.WriteFile(filepath.Join(dir, "eargasm-update.exe"), data, 0700))
	sum := fmt.Sprintf("%x", sha256.Sum256(data))
	if removeCopy(base, name, "wrong") == nil || removeCopy(base, name+"/../"+name, sum) == nil {
		t.Fatal("accepted invalid helper")
	}
	mustInstall(t, removeCopy(base, name, sum))
}
