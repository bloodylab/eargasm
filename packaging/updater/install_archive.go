package main

import (
	"archive/tar"
	"archive/zip"
	"bytes"
	"compress/gzip"
	"errors"
	"io"
	"io/fs"
	"os"
	"path/filepath"
	"runtime"
	"strings"
)

var errInstall = errors.New("unsafe or unsupported Eargasm installation")

type layout struct {
	folder, app, helper, assets string
	managed                     bool
}

func packageLayout(platform, arch string) (layout, error) {
	switch {
	case platform == "darwin" && arch == "arm64":
		return layout{"Eargasm.app", "Contents/MacOS/Eargasm", "Contents/MacOS/eargasm-update", "Contents/Resources/assets", false}, nil
	case platform == "windows" && arch == "amd64":
		return layout{"Eargasm-windows-x86_64", "Eargasm.exe", "eargasm-update.exe", "assets", false}, nil
	case platform == "linux" && (arch == "amd64" || arch == "arm64"):
		if arch == "amd64" {
			arch = "x86_64"
		}
		return layout{"Eargasm-linux-" + arch, "eargasm", "eargasm-update", "assets", false}, nil
	}
	return layout{}, errInstall
}

// The signed archive is still untrusted as a filesystem. Extract only plain
// files and directories into an empty private tree, with no inherited modes.
func (l layout) extract(data []byte, dir string) error {
	budget := int64(512 << 20)
	count := 0
	entry := func(name string, mode fs.FileMode, r io.Reader) error {
		count++
		if strings.HasSuffix(l.app, ".exe") {
			name = strings.ReplaceAll(name, "\\", "/")
		}
		if mode.IsDir() {
			name = strings.TrimSuffix(name, "/")
		}
		if count > 4096 || len(name) > 512 || !fs.ValidPath(name) || strings.ContainsAny(name, "\\:\x00") || (!mode.IsDir() && !mode.IsRegular()) {
			return errInstall
		}
		if name == l.folder && mode.IsDir() {
			return nil
		}
		rel, ok := strings.CutPrefix(name, l.folder+"/")
		if !ok || !filepath.IsLocal(rel) || rel == ".eargasm-install" {
			return errInstall
		}
		dest := filepath.Join(dir, rel)
		if mode.IsDir() {
			return os.MkdirAll(dest, 0755)
		}
		if err := os.MkdirAll(filepath.Dir(dest), 0755); err != nil {
			return err
		}
		perm := fs.FileMode(0644)
		if rel == l.app || rel == l.helper || rel == "install" {
			perm = 0755
		}
		out, err := os.OpenFile(dest, os.O_CREATE|os.O_EXCL|os.O_WRONLY, perm)
		if err != nil {
			return err
		}
		n, err := io.Copy(out, io.LimitReader(r, budget+1))
		err = errors.Join(err, out.Close())
		budget -= n
		if budget < 0 {
			return errInstall
		}
		return err
	}
	if l.app == "eargasm" {
		gz, err := gzip.NewReader(bytes.NewReader(data))
		if err != nil {
			return err
		}
		defer gz.Close()
		tr := tar.NewReader(gz)
		for {
			h, err := tr.Next()
			if err == io.EOF {
				break
			}
			if err != nil {
				return err
			}
			if h.Typeflag != tar.TypeDir && h.Typeflag != tar.TypeReg {
				return errInstall
			}
			if err := entry(h.Name, h.FileInfo().Mode(), tr); err != nil {
				return err
			}
		}
	} else {
		zr, err := zip.NewReader(bytes.NewReader(data), int64(len(data)))
		if err != nil {
			return err
		}
		for _, f := range zr.File {
			r, err := f.Open()
			if err != nil {
				return err
			}
			if err := errors.Join(entry(f.Name, f.Mode(), r), r.Close()); err != nil {
				return err
			}
		}
	}
	if l.managed {
		if err := os.Remove(filepath.Join(dir, "install")); err != nil {
			return err
		}
		if err := os.WriteFile(filepath.Join(dir, ".eargasm-install"), nil, 0644); err != nil {
			return err
		}
	}
	return l.validate(dir)
}

func (l layout) validate(dir string) error {
	required := []string{l.app, l.helper, l.assets + "/eargasm.png", l.assets + "/body.ttf"}
	switch l.app {
	case "eargasm":
		required = append(required, "eargasm.desktop")
		if l.managed {
			marker, err := os.Lstat(filepath.Join(dir, ".eargasm-install"))
			if err != nil || !marker.Mode().IsRegular() || marker.Size() != 0 {
				return errInstall
			}
		} else {
			required = append(required, "install")
		}
	case "Contents/MacOS/Eargasm":
		required = append(required, "Contents/Info.plist", "Contents/_CodeSignature/CodeResources")
	}
	for _, name := range required {
		st, err := os.Lstat(filepath.Join(dir, name))
		if err != nil || !st.Mode().IsRegular() || st.Size() == 0 {
			return errInstall
		}
		if (name == l.app || name == l.helper) && runtime.GOOS != "windows" && !strings.HasSuffix(name, ".exe") && st.Mode()&0111 == 0 {
			return errInstall
		}
	}
	return nil
}
