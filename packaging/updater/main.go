package main

import (
	"bytes"
	"crypto/ed25519"
	"crypto/sha256"
	_ "embed"
	"encoding/hex"
	"errors"
	"fmt"
	"io"
	"net/http"
	"net/url"
	"os"
	"path/filepath"
	"runtime"
	"time"

	"github.com/bloodylab/eargasm/packaging/updater/internal/release"
)

//go:embed public.key
var publicKey string

var version string // -ldflags "-X main.version=X.Y.Z"

const releases = "https://github.com/bloodylab/eargasm/releases/"
const latest = releases + "latest/download/"

var archiveName = release.Archives[runtime.GOOS+"/"+runtime.GOARCH]

func redirect(req *http.Request, via []*http.Request) error {
	u := req.URL
	if len(via) <= 5 && u.Scheme == "https" && u.User == nil {
		switch u.Host {
		case "github.com", "release-assets.githubusercontent.com", "objects.githubusercontent.com":
			return nil
		}
	}
	return errors.New("untrusted redirect")
}

func download(client *http.Client, url string, dst io.Writer, limit int64) error {
	resp, err := client.Get(url)
	if err != nil {
		return err
	}
	defer resp.Body.Close()
	if resp.StatusCode != http.StatusOK || resp.ContentLength > limit {
		return errors.New("unexpected download response")
	}
	n, err := io.Copy(dst, io.LimitReader(resp.Body, limit+1))
	if err != nil {
		return err
	}
	if n == 0 || n > limit || (resp.ContentLength >= 0 && n != resp.ContentLength) {
		return errors.New("invalid download length")
	}
	return nil
}

func signedArchiveDigest(manifest, signature []byte) ([32]byte, error) {
	var digest [32]byte
	m, err := release.Verify(manifest, signature, publicKey)
	if err != nil || archiveName == "" || !release.Newer(m.Version, version) {
		return digest, errors.New("invalid update")
	}
	_, err = hex.Decode(digest[:], []byte(m.Assets[archiveName].SHA256))
	return digest, err
}

func stage(client *http.Client, m release.Manifest, data, sig []byte, parent int, apply func(string, int) error) error {
	dir, err := os.MkdirTemp("", "eargasm-update-*")
	if err != nil {
		return err
	}
	defer os.RemoveAll(dir)
	if err = os.WriteFile(filepath.Join(dir, "updates.json"), data, 0600); err != nil {
		return err
	}
	if err = os.WriteFile(filepath.Join(dir, "updates.sig"), sig, 0600); err != nil {
		return err
	}
	path := filepath.Join(dir, archiveName)
	file, err := os.OpenFile(path, os.O_CREATE|os.O_EXCL|os.O_WRONLY, 0600)
	if err != nil {
		return err
	}
	h := sha256.New()
	asset := m.Assets[archiveName]
	url := releases + "download/v" + m.Version + "/" + archiveName
	err = download(client, url, io.MultiWriter(file, h), asset.Size)
	if err = errors.Join(err, file.Close()); err != nil {
		return err
	}
	info, err := os.Stat(path)
	if err != nil || info.Size() != asset.Size || hex.EncodeToString(h.Sum(nil)) != asset.SHA256 {
		return errors.New("archive mismatch")
	}
	return apply(path, parent)
}

func run(args []string, transport http.RoundTripper, apply func(string, int) error) string {
	check := len(args) == 2 && args[0] == "check"
	update := len(args) == 3 && args[0] == "install" && release.Newer(args[2], version)
	if (!check && !update) || args[1] != version || !release.Valid(version) || archiveName == "" {
		return "error"
	}

	parent := os.Getppid()
	client := &http.Client{Transport: transport, Timeout: 15 * time.Second, CheckRedirect: redirect}
	var data, sig bytes.Buffer
	if download(client, latest+"updates.json", &data, release.MaxManifest) != nil ||
		download(client, latest+"updates.sig", &sig, ed25519.SignatureSize) != nil {
		return "error"
	}
	m, err := release.Verify(data.Bytes(), sig.Bytes(), publicKey)
	if err != nil {
		return "error"
	}
	if check {
		if release.Newer(m.Version, version) {
			return "available " + m.Version
		}
		return "current"
	}
	if args[2] != m.Version {
		return "error"
	}
	client.Timeout = 5 * time.Minute
	if stage(client, m, data.Bytes(), sig.Bytes(), parent, apply) != nil {
		return "error"
	}
	return "ready"
}

func updateTransport(proxy string) (*http.Transport, error) {
	t := http.DefaultTransport.(*http.Transport).Clone()
	switch proxy {
	case "", "system":
	case "direct":
		t.Proxy = nil
	default:
		u, err := url.Parse(proxy)
		if err != nil || u.Hostname() == "" || u.Port() == "" || u.User != nil || u.Path != "" || u.RawQuery != "" || u.Fragment != "" {
			return nil, errors.New("invalid proxy")
		}
		switch u.Scheme {
		case "http", "https", "socks5", "socks5h":
			t.Proxy = http.ProxyURL(u)
		default:
			return nil, errors.New("unsupported proxy")
		}
	}
	return t, nil
}

func main() {
	if len(os.Args) > 1 && os.Args[1] == "cleanup" {
		if cleanup(os.Args[2:]) != nil {
			os.Exit(1)
		}
		return
	}
	// The internal finalizer owns its stdout pipe for the staging handshake.
	if len(os.Args) > 1 && os.Args[1] == "finalize" {
		if finalize(os.Args[2:]) != nil {
			os.Exit(1)
		}
		return
	}
	transport, err := updateTransport(os.Getenv("EARGASM_UPDATE_PROXY"))
	if err != nil {
		os.Exit(1)
	}
	os.Unsetenv("EARGASM_UPDATE_PROXY")
	result := run(os.Args[1:], transport, install)
	fmt.Println(result)
	if result == "error" {
		os.Exit(1)
	}
}
