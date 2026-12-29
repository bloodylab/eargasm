package main

import (
	"errors"
	"os/exec"
	"syscall"
)

func detach(cmd *exec.Cmd) {
	const detachedProcess = 0x8
	cmd.SysProcAttr = &syscall.SysProcAttr{CreationFlags: detachedProcess | syscall.CREATE_NEW_PROCESS_GROUP}
}

func exited(pid int) bool {
	h, err := syscall.OpenProcess(syscall.SYNCHRONIZE, false, uint32(pid))
	if err != nil {
		return err == syscall.Errno(87)
	} // ERROR_INVALID_PARAMETER: PID is gone.
	defer syscall.CloseHandle(h)
	status, err := syscall.WaitForSingleObject(h, 0)
	return err == nil && status == syscall.WAIT_OBJECT_0
}

func transientLock(err error) bool {
	return errors.Is(err, syscall.ERROR_ACCESS_DENIED) || errors.Is(err, syscall.Errno(32))
}
