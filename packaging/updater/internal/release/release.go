// Package release defines the signed wire format shared by the updater and release job.
package release

import (
	"bytes"
	"crypto/ed25519"
	"crypto/sha256"
	"encoding/base64"
	"encoding/hex"
	"encoding/json"
	"errors"
	"slices"
	"strconv"
	"strings"
)

const MaxArchive = 256 << 20
const MaxManifest = 16 << 10

var Archives = map[string]string{
	"darwin/arm64":  "Eargasm-macos-arm64.zip",
	"linux/arm64":   "Eargasm-linux-arm64.tar.gz",
	"linux/amd64":   "Eargasm-linux-x86_64.tar.gz",
	"windows/amd64": "Eargasm-windows-x86_64.zip",
}

type Asset struct {
	Size   int64  `json:"size"`
	SHA256 string `json:"sha256"`
}

type Manifest struct {
	Version string           `json:"version"`
	Assets  map[string]Asset `json:"assets"`
}

func parse(s string) ([3]uint64, bool) {
	var parts [3]uint64
	fields := strings.Split(s, ".")
	if len(fields) != len(parts) {
		return parts, false
	}
	for i, field := range fields {
		n, err := strconv.ParseUint(field, 10, 64)
		if err != nil || strconv.FormatUint(n, 10) != field {
			return parts, false
		}
		parts[i] = n
	}
	return parts, true
}

func Valid(s string) bool { _, ok := parse(s); return ok }

func Newer(next, current string) bool {
	a, ok := parse(next)
	b, valid := parse(current)
	return ok && valid && slices.Compare(a[:], b[:]) > 0
}

func PublicKey(encoded string) (ed25519.PublicKey, error) {
	key, err := base64.StdEncoding.Strict().DecodeString(strings.TrimSpace(encoded))
	if err != nil || len(key) != ed25519.PublicKeySize {
		return nil, errors.New("invalid public key")
	}
	return key, nil
}

func Verify(data, sig []byte, encodedKey string) (Manifest, error) {
	var m Manifest
	key, err := PublicKey(encodedKey)
	if err != nil || len(data) > MaxManifest || !ed25519.Verify(key, data, sig) {
		return m, errors.New("invalid update signature")
	}
	if err := json.Unmarshal(data, &m); err != nil {
		return Manifest{}, err
	}
	// Require the signer's exact encoding to rule out duplicate and unknown fields.
	canonical, err := json.Marshal(m)
	if err != nil || !bytes.Equal(data, canonical) || !Valid(m.Version) || len(m.Assets) != len(Archives) {
		return Manifest{}, errors.New("invalid manifest")
	}
	for _, name := range Archives {
		asset := m.Assets[name]
		digest, err := hex.DecodeString(asset.SHA256)
		if err != nil || len(digest) != sha256.Size || hex.EncodeToString(digest) != asset.SHA256 ||
			asset.Size <= 0 || asset.Size > MaxArchive {
			return Manifest{}, errors.New("invalid asset")
		}
	}
	return m, nil
}
