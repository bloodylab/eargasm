//go:build darwin || linux

package main

import (
	"os/exec"
	"syscall"
)

func detach(cmd *exec.Cmd) { cmd.SysProcAttr = &syscall.SysProcAttr{Setsid: true} }
func exited(pid int) bool  { return syscall.Kill(pid, 0) == syscall.ESRCH }

func transientLock(error) bool { return false }
