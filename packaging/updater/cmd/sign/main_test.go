package main

import (
	"crypto/ed25519"
	"crypto/sha256"
	"encoding/base64"
	"encoding/hex"
	"os"
	"testing"

	"github.com/bloodylab/eargasm/packaging/updater/internal/release"
)

func TestSign(t *testing.T) {
	t.Chdir(t.TempDir())
	pub, key, err := ed25519.GenerateKey(nil)
	if err != nil {
		t.Fatal(err)
	}
	write := func(name string, b []byte) {
		if err := os.WriteFile(name, b, 0600); err != nil {
			t.Fatal(err)
		}
	}
	encoded := base64.StdEncoding.EncodeToString(pub)
	write("public.key", []byte(encoded+"\n"))
	for _, name := range release.Archives {
		write(name, []byte(name))
	}
	for _, bad := range []string{"", "invalid", base64.StdEncoding.EncodeToString(make([]byte, 31)), base64.StdEncoding.EncodeToString(make([]byte, 32))} {
		t.Setenv("EARGASM_UPDATE_SEED", bad)
		if sign("1.2.3", ".") == nil {
			t.Fatal("invalid seed accepted")
		}
	}
	t.Setenv("EARGASM_UPDATE_SEED", base64.StdEncoding.EncodeToString(key.Seed()))
	if sign("v1.2.3", ".") == nil {
		t.Fatal("invalid version accepted")
	}
	if err := sign("1.2.3", "."); err != nil {
		t.Fatal(err)
	}
	read := func(name string) []byte {
		b, err := os.ReadFile(name)
		if err != nil {
			t.Fatal(err)
		}
		return b
	}
	m, err := release.Verify(read("updates.json"), read("updates.sig"), encoded)
	if err != nil || m.Version != "1.2.3" || len(m.Assets) != 4 {
		t.Fatal("invalid output", err)
	}
	for _, name := range []string{"Eargasm-macos-arm64.zip", "Eargasm-windows-x86_64.zip", "Eargasm-linux-arm64.tar.gz", "Eargasm-linux-x86_64.tar.gz"} {
		sum := sha256.Sum256([]byte(name))
		if m.Assets[name].SHA256 != hex.EncodeToString(sum[:]) || m.Assets[name].Size != int64(len(name)) {
			t.Fatal(name)
		}
	}
	name := release.Archives["linux/arm64"]
	write(name, nil)
	if sign("1.2.3", ".") == nil {
		t.Fatal("empty archive accepted")
	}
	if err := os.Remove(name); err != nil {
		t.Fatal(err)
	}
	if sign("1.2.3", ".") == nil {
		t.Fatal("missing archive accepted")
	}
}
