package main

import (
	"crypto/ed25519"
	"crypto/sha256"
	"encoding/base64"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"os"
	"path/filepath"

	"github.com/bloodylab/eargasm/packaging/updater/internal/release"
)

func main() {
	if len(os.Args) != 3 {
		fmt.Fprintln(os.Stderr, "usage: sign VERSION DIRECTORY")
		os.Exit(1)
	}
	if err := sign(os.Args[1], os.Args[2]); err != nil {
		fmt.Fprintln(os.Stderr, err)
		os.Exit(1)
	}
}

func hashArchive(path string) (release.Asset, error) {
	file, err := os.Open(path)
	if err != nil {
		return release.Asset{}, err
	}
	defer file.Close()
	h := sha256.New()
	n, err := io.Copy(h, io.LimitReader(file, release.MaxArchive+1))
	if err != nil || n < 1 || n > release.MaxArchive {
		return release.Asset{}, errors.New("invalid archive")
	}
	return release.Asset{Size: n, SHA256: hex.EncodeToString(h.Sum(nil))}, nil
}

func sign(version, dir string) error {
	if !release.Valid(version) {
		return errors.New("invalid release version")
	}
	seed, err := base64.StdEncoding.Strict().DecodeString(os.Getenv("EARGASM_UPDATE_SEED"))
	if err != nil || len(seed) != ed25519.SeedSize {
		return errors.New("invalid signing seed")
	}
	key := ed25519.NewKeyFromSeed(seed)
	raw, err := os.ReadFile("public.key")
	if err != nil {
		return err
	}
	pub, err := release.PublicKey(string(raw))
	if err != nil || !pub.Equal(key.Public()) {
		return errors.New("signing key mismatch")
	}
	m := release.Manifest{Version: version, Assets: make(map[string]release.Asset)}
	for _, name := range release.Archives {
		asset, err := hashArchive(filepath.Join(dir, name))
		if err != nil {
			return err
		}
		m.Assets[name] = asset
	}
	data, err := json.Marshal(m)
	if err != nil {
		return err
	}
	if err = os.WriteFile(filepath.Join(dir, "updates.json"), data, 0644); err != nil {
		return err
	}
	return os.WriteFile(filepath.Join(dir, "updates.sig"), ed25519.Sign(key, data), 0644)
}
