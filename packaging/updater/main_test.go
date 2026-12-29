package main

import (
	"bytes"
	"crypto/ed25519"
	"crypto/sha256"
	"encoding/base64"
	"encoding/hex"
	"encoding/json"
	"errors"
	"io"
	"net/http"
	"os"
	"path/filepath"
	"runtime"
	"strings"
	"testing"

	"github.com/bloodylab/eargasm/packaging/updater/internal/release"
)

type fakeTransport func(*http.Request) (*http.Response, error)

func (fn fakeTransport) RoundTrip(r *http.Request) (*http.Response, error) { return fn(r) }

func fixture(t *testing.T, next string) (map[string][]byte, ed25519.PrivateKey) {
	t.Helper()
	pub, key, err := ed25519.GenerateKey(nil)
	if err != nil {
		t.Fatal(err)
	}
	oldKey, oldVersion, oldName := publicKey, version, archiveName
	t.Cleanup(func() { publicKey, version, archiveName = oldKey, oldVersion, oldName })
	publicKey = base64.StdEncoding.EncodeToString(pub)
	version = "1.2.9"
	if archiveName == "" {
		archiveName = release.Archives["linux/amd64"]
	}
	m := release.Manifest{Version: next, Assets: map[string]release.Asset{}}
	for _, name := range release.Archives {
		sum := sha256.Sum256([]byte(name))
		m.Assets[name] = release.Asset{Size: int64(len(name)), SHA256: hex.EncodeToString(sum[:])}
	}
	data, err := json.Marshal(m)
	if err != nil {
		t.Fatal(err)
	}
	return map[string][]byte{
		latest + "updates.json":                            data,
		latest + "updates.sig":                             ed25519.Sign(key, data),
		releases + "download/v" + next + "/" + archiveName: []byte(archiveName),
	}, key
}

func serve(t *testing.T, files map[string][]byte) fakeTransport {
	return func(r *http.Request) (*http.Response, error) {
		if _, ok := r.Context().Deadline(); !ok {
			t.Error("missing timeout")
		}
		body, ok := files[r.URL.String()]
		if !ok {
			t.Fatalf("unexpected request %s", r.URL)
		}
		return &http.Response{StatusCode: 200, Body: io.NopCloser(bytes.NewReader(body)), ContentLength: -1}, nil
	}
}

func TestUpdate(t *testing.T) {
	files, _ := fixture(t, "1.2.10")
	client := serve(t, files)
	if got := run([]string{"check", version}, client, nil); got != "available 1.2.10" {
		t.Fatal(got)
	}
	for _, fail := range []bool{false, true} {
		var dir string
		apply := func(path string, pid int) error {
			dir = filepath.Dir(path)
			if pid != os.Getppid() || filepath.Base(path) != archiveName {
				t.Fatal("wrong install arguments")
			}
			info, err := os.Stat(dir)
			if err != nil || runtime.GOOS != "windows" && info.Mode().Perm()&0077 != 0 {
				t.Fatal("directory is not private")
			}
			read := func(name string) []byte {
				data, err := os.ReadFile(filepath.Join(dir, name))
				if err != nil {
					t.Fatal(err)
				}
				return data
			}
			digest, err := signedArchiveDigest(read("updates.json"), read("updates.sig"))
			if err != nil || digest != sha256.Sum256(read(archiveName)) {
				t.Fatal("staged digest mismatch")
			}
			if fail {
				return errors.New("install failed")
			}
			return nil
		}
		want := "ready"
		if fail {
			want = "error"
		}
		if got := run([]string{"install", version, "1.2.10"}, client, apply); got != want {
			t.Fatal(got)
		}
		if _, err := os.Stat(dir); dir == "" || !errors.Is(err, os.ErrNotExist) {
			t.Fatal("staging cleanup failed")
		}
	}
}

func TestReplay(t *testing.T) {
	for _, next := range []string{"1.2.9", "1.2.8"} {
		files, _ := fixture(t, next)
		if got := run([]string{"check", version}, serve(t, files), nil); got != "current" {
			t.Fatal(got)
		}
		if got := run([]string{"install", version, next}, serve(t, nil), nil); got != "error" {
			t.Fatal(got)
		}
		if _, err := signedArchiveDigest(files[latest+"updates.json"], files[latest+"updates.sig"]); err == nil {
			t.Fatal("accepted replay")
		}
	}
}

func TestArguments(t *testing.T) {
	files, _ := fixture(t, "1.2.10")
	for _, args := range [][]string{nil, {"check"}, {"install", version}, {"check", "1.0.0"}, {"install", "1.0.0", "1.2.10"}, {"check", version, "extra"}, {"install", version, "v1.2.10"}, {"other", version}} {
		if run(args, serve(t, nil), nil) != "error" {
			t.Fatal(args)
		}
	}
	delete(files, releases+"download/v1.2.10/"+archiveName)
	if run([]string{"install", version, "1.2.11"}, serve(t, files), nil) != "error" {
		t.Fatal("target changed")
	}
}

func TestInvalidUpdate(t *testing.T) {
	for _, kind := range []string{"unsigned", "bad signature", "tampered", "wrong key", "oversized manifest", "oversized signature", "bad JSON", "duplicate version", "invalid version", "missing asset", "invalid hash", "invalid size", "short", "long", "corrupt"} {
		t.Run(kind, func(t *testing.T) {
			files, key := fixture(t, "1.2.10")
			meta, sig, asset := latest+"updates.json", latest+"updates.sig", releases+"download/v1.2.10/"+archiveName
			switch kind {
			case "unsigned":
				files[sig] = nil
			case "bad signature":
				files[sig][0] ^= 1
			case "tampered":
				files[meta] = bytes.Replace(files[meta], []byte("1.2.10"), []byte("1.2.11"), 1)
			case "wrong key":
				publicKey = base64.StdEncoding.EncodeToString(make([]byte, 32))
			case "oversized manifest":
				files[meta] = make([]byte, release.MaxManifest+1)
			case "oversized signature":
				files[sig] = append(files[sig], 0)
			case "short":
				files[asset] = files[asset][1:]
			case "long":
				files[asset] = append(files[asset], 0)
			case "corrupt":
				files[asset][0] ^= 1
			default:
				var m release.Manifest
				if err := json.Unmarshal(files[meta], &m); err != nil {
					t.Fatal(err)
				}
				a := m.Assets[archiveName]
				switch kind {
				case "invalid version":
					m.Version = "1.2.10-rc1"
				case "missing asset":
					delete(m.Assets, archiveName)
				case "invalid hash":
					a.SHA256 = strings.Repeat("x", 64)
					m.Assets[archiveName] = a
				case "invalid size":
					a.Size = release.MaxArchive + 1
					m.Assets[archiveName] = a
				}
				files[meta], _ = json.Marshal(m)
				if kind == "bad JSON" {
					files[meta] = []byte("{")
				}
				if kind == "duplicate version" {
					files[meta] = append([]byte(`{"version":"1.0.0",`), files[meta][1:]...)
				}
				files[sig] = ed25519.Sign(key, files[meta])
			}
			if run([]string{"install", version, "1.2.10"}, serve(t, files), func(string, int) error { t.Fatal("installer called"); return nil }) != "error" {
				t.Fatal("accepted invalid update")
			}
			if kind != "short" && kind != "long" && kind != "corrupt" {
				if run([]string{"check", version}, serve(t, files), nil) != "error" {
					t.Fatal("invalid check")
				}
				if _, err := signedArchiveDigest(files[meta], files[sig]); err == nil {
					t.Fatal("invalid digest")
				}
			}
		})
	}
}

func TestRedirect(t *testing.T) {
	for _, target := range []string{"http://github.com/x", "https://github.com.evil.example", "https://user@github.com", "https://github.com:444", "https://evil.example", "https://release-assets.githubusercontent.com/x"} {
		r, err := http.NewRequest("GET", target, nil)
		if err != nil {
			t.Fatal(err)
		}
		if (redirect(r, nil) == nil) != (target == "https://release-assets.githubusercontent.com/x") {
			t.Fatal(target)
		}
		if redirect(r, make([]*http.Request, 6)) == nil {
			t.Fatal("redirect loop")
		}
	}
}

func TestDownloadBounds(t *testing.T) {
	for _, tc := range []struct {
		status int
		length int64
		body   string
	}{{404, 1, "x"}, {206, 1, "x"}, {200, 2, "x"}, {200, 3, "xxx"}, {200, -1, "xxx"}, {200, 0, ""}} {
		client := &http.Client{Transport: fakeTransport(func(*http.Request) (*http.Response, error) {
			return &http.Response{StatusCode: tc.status, ContentLength: tc.length, Body: io.NopCloser(strings.NewReader(tc.body))}, nil
		})}
		if download(client, latest, io.Discard, 2) == nil {
			t.Fatal(tc)
		}
	}
}

func TestEmbeddedKey(t *testing.T) {
	if _, err := release.PublicKey(publicKey); err != nil {
		t.Fatal(err)
	}
}

func TestProxyRouting(t *testing.T) {
	system, err := updateTransport("system")
	if err != nil || system.Proxy == nil {
		t.Fatal("missing system proxy")
	}
	direct, err := updateTransport("direct")
	if err != nil || direct.Proxy != nil {
		t.Fatal("direct must bypass environment")
	}
	for _, proxy := range []string{"socks5h://localhost:9000", "https://proxy.invalid:443"} {
		tr, err := updateTransport(proxy)
		mustInstall(t, err)
		url, err := tr.Proxy(nil)
		if err != nil || url.String() != proxy {
			t.Fatal("wrong proxy")
		}
	}
	for _, proxy := range []string{"file:///tmp/x", "http://user:pass@localhost:80", "bad"} {
		if _, err := updateTransport(proxy); err == nil {
			t.Fatal("accepted invalid proxy")
		}
	}
}
