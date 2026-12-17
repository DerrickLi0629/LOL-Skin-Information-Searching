"""Launch the app and its GUI tests on a temporary, non-interactive Windows desktop.
The visible desktop is never switched. Fail closed if isolation isn't available.
"""
import ctypes as c
from ctypes import wintypes as w
from pathlib import Path
import os
import runpy
import subprocess
import sys
import tempfile
import uuid

u=c.WinDLL("user32",use_last_error=True)
k=c.WinDLL("kernel32",use_last_error=True)
u.CreateDesktopW.argtypes=[w.LPCWSTR,w.LPCWSTR,c.c_void_p,w.DWORD,w.DWORD,c.c_void_p]
u.CreateDesktopW.restype=w.HANDLE
u.GetThreadDesktop.argtypes=[w.DWORD]
u.GetThreadDesktop.restype=w.HANDLE
u.GetUserObjectInformationW.argtypes=[w.HANDLE,c.c_int,w.LPVOID,w.DWORD,c.POINTER(w.DWORD)]
u.CloseDesktop.argtypes=[w.HANDLE]
k.GetCurrentThreadId.restype=w.DWORD
k.WaitForSingleObject.argtypes=[w.HANDLE,w.DWORD]
k.WaitForSingleObject.restype=w.DWORD
k.GetExitCodeProcess.argtypes=[w.HANDLE,c.POINTER(w.DWORD)]
k.CloseHandle.argtypes=[w.HANDLE]

class StartInfo(c.Structure):
    _fields_=[('cb',w.DWORD),('reserved',w.LPWSTR),('desktop',w.LPWSTR),('title',w.LPWSTR),
              ('x',w.DWORD),('y',w.DWORD),('width',w.DWORD),('height',w.DWORD),
              ('columns',w.DWORD),('rows',w.DWORD),('fill',w.DWORD),('flags',w.DWORD),
              ('show',w.WORD),('extra',w.WORD),('data',c.c_void_p),
              ('stdin',w.HANDLE),('stdout',w.HANDLE),('stderr',w.HANDLE)]
class ProcessInfo(c.Structure):
    _fields_=[('process',w.HANDLE),('thread',w.HANDLE),('pid',w.DWORD),('tid',w.DWORD)]
k.CreateProcessW.argtypes=[w.LPCWSTR,w.LPWSTR,w.LPVOID,w.LPVOID,w.BOOL,w.DWORD,w.LPVOID,w.LPCWSTR,c.POINTER(StartInfo),c.POINTER(ProcessInfo)]

def current_name():
    handle=u.GetThreadDesktop(k.GetCurrentThreadId())
    name=c.create_unicode_buffer(256)
    size=w.DWORD()
    if not u.GetUserObjectInformationW(handle,2,name,c.sizeof(name),c.byref(size)):
        raise c.WinError(c.get_last_error())
    return name.value

class Process:
    def __init__(self, command, desktop, env=None):
        si=StartInfo(cb=c.sizeof(StartInfo),desktop=desktop,flags=1,show=4)
        pi=ProcessInfo()
        line=c.create_unicode_buffer(subprocess.list2cmdline(list(map(str,command))))
        block=None
        if env is not None:
            block=c.create_unicode_buffer(''.join(f'{key}={val}\0' for key,val in sorted(env.items(),key=lambda kv:kv[0].upper()))+'\0')
        flags=0x08000000|0x400  # no console, unicode environment
        if not k.CreateProcessW(str(command[0]),line,None,None,False,flags,block,None,c.byref(si),c.byref(pi)):
            raise c.WinError(c.get_last_error())
        self.pid,self._handle,self.returncode=pi.pid,pi.process,None
        k.CloseHandle(pi.thread)
    def poll(self):
        if self.returncode is None and k.WaitForSingleObject(self._handle,0)==0:
            result=w.DWORD()
            if not k.GetExitCodeProcess(self._handle,c.byref(result)):
                raise c.WinError(c.get_last_error())
            self.returncode=result.value
            k.CloseHandle(self._handle)
            self._handle=None
        return self.returncode
    def wait(self,timeout=None):
        if self.returncode is None:
            result=k.WaitForSingleObject(self._handle,0xFFFFFFFF if timeout is None else round(timeout*1000))
            if result==258:raise subprocess.TimeoutExpired("isolated GUI test",timeout)
            if result!=0:raise c.WinError(c.get_last_error())
        return self.poll()
    def terminate(self):
        if self.poll() is None:
            k.TerminateProcess(w.HANDLE(self._handle),1)

def app(command,env=None):
    name=current_name()
    if not name.startswith("SkinUiTest-") or name!=os.environ.get("SKIN_UI_DESKTOP"):
        raise RuntimeError("No test desktop. App launch skipped.")
    return Process(command,name,env)

def run(command):
    name='SkinUiTest-'+uuid.uuid4().hex
    desk=u.CreateDesktopW(name,None,None,0,0xC7,None)
    if not desk:raise c.WinError(c.get_last_error())
    try:
        with tempfile.TemporaryDirectory(prefix="skin-ui-log-") as temp:
            log=Path(temp)/'result.log'
            p=Process([sys.executable,'-u',Path(__file__).resolve(),'--worker',name,log,*command],name)
            try:
                code=p.wait(240)
            except subprocess.TimeoutExpired:
                p.terminate()
                p.wait()
                raise
            if log.exists():print(log.read_text(encoding='utf8'),end='')
            else:raise RuntimeError("Isolated worker did not start")
            return code
    finally:
        u.CloseDesktop(desk)

if __name__=='__main__':
    if len(sys.argv)>1 and sys.argv[1]=='--worker':
        import traceback
        with open(sys.argv[3],'w',encoding='utf8',buffering=1) as log:
            sys.stdout=sys.stderr=log
            try:
                if current_name()!=sys.argv[2]:raise RuntimeError("Test desktop name mismatch")
                os.environ['SKIN_UI_DESKTOP']=sys.argv[2]
                sys.argv=sys.argv[4:]
                sys.path.insert(0,str(Path(sys.argv[0]).resolve().parent))
                runpy.run_path(sys.argv[0],run_name='__main__')
            except Exception:
                traceback.print_exc()
                raise SystemExit(1)
    else:raise SystemExit(run(sys.argv[1:]))
