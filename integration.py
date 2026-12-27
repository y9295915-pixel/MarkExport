import win32process,win32event,shutil,ctypes,uuid,hashlib,os,subprocess,sys,tempfile,time,zipfile
from pathlib import Path
src=Path(sys.argv[1])
if hashlib.sha256(src.read_bytes()).hexdigest()!='b8bc370b76653c194caf32450056030be580b9fa97348fb31b2e2e61ee8d2393':
    raise ValueError('Expected Notepad++ 8.8.8 portable x64 ZIP')
with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    zipfile.ZipFile(src).extractall(root)
    plugin=root/'plugins'/'MarkExport'
    plugin.mkdir()
    shutil.copy2(Path(__file__).with_name("MarkExport.dll"),plugin)
    plugin=root/'plugins'/'ExportProbe'
    plugin.mkdir()
    subprocess.run(['g++','-std=c++17','-O2','-static','-shared',str(Path(__file__).with_name('integration.cpp')),'-o',str(plugin/'ExportProbe.dll'),'-lcomdlg32','-luser32'],check=True)
    sample=root/'sample.cpp'
    sample.write_bytes('int 中文 = 3;\r\n// <&> {\\} 🙂'.encode('utf-8-sig'))
    original=sample.read_bytes()
    si=win32process.STARTUPINFO()
    si.dwFlags|=subprocess.STARTF_USESHOWWINDOW
    si.wShowWindow=0
    u=ctypes.WinDLL("user32",use_last_error=True)
    for name in ("GetProcessWindowStation","CreateWindowStationW","CreateDesktopW"):
        getattr(u,name).restype=ctypes.c_void_p
    desktop="MarkExport"+uuid.uuid4().hex
    old=u.GetProcessWindowStation()
    private=u.CreateWindowStationW(None,0,0x37f,None)
    if not private or not u.SetProcessWindowStation(ctypes.c_void_p(private)):raise ctypes.WinError(ctypes.get_last_error())
    station=ctypes.create_unicode_buffer(200)
    if not u.GetUserObjectInformationW(ctypes.c_void_p(private),2,station,400,None):raise ctypes.WinError(ctypes.get_last_error())
    desk=u.CreateDesktopW(desktop,None,None,0,0x10000000,None)
    if not desk or not u.SetProcessWindowStation(ctypes.c_void_p(old)):raise ctypes.WinError(ctypes.get_last_error())
    si.lpDesktop=station.value+"\\"+desktop
    cmd=subprocess.list2cmdline([root/'notepad++.exe','-multiInst','-nosession','-noUpdater',sample])
    p,thread,_,_=win32process.CreateProcess(None,cmd,None,None,False,0,dict(os.environ,MARKEXPORT_TEST_DIR=tmp),tmp,si)
    try:
        result=root/'result.txt'
        for _ in range(150):
            if result.exists() or win32event.WaitForSingleObject(p,0)==0:break
            time.sleep(.1)
        print(result.read_text('utf8') if result.exists() else win32process.GetExitCodeProcess(p))
        assert result.read_text('utf8').endswith('PASS')
        assert 'color:#8000ff;background-color:#00ffff;">int' in (root/'out.html').read_text('utf8')
        assert 'background-color:#ffff00;">中文' in (root/'out.html').read_text('utf8')
        from playwright.sync_api import sync_playwright
        with sync_playwright() as w:
            browser=w.chromium.launch(channel='msedge')
            page=browser.new_page()
            page.goto((root/'out.html').as_uri())
            assert page.locator('pre').text_content()==original.decode('utf-8-sig').replace('\r\n','\n')
            assert page.get_by_text('中文',exact=True).evaluate('(el)=>getComputedStyle(el).backgroundColor')=='rgb(255, 255, 0)'
            browser.close()
            print('PASS Edge text and highlight')
        subprocess.run(['powershell.exe','-NoProfile','-Command',r"""
        Add-Type -AssemblyName System.Windows.Forms
        $r=New-Object System.Windows.Forms.RichTextBox
        $r.Rtf=[IO.File]::ReadAllText((Join-Path $env:MARKEXPORT_TEST_DIR 'out.rtf'))
        $r.Select(4,2)
        if ($r.SelectedText -ne '中文' -or $r.SelectionBackColor.ToArgb() -ne -256 -or !$r.Text.Contains('🙂')) {throw 'RTF round trip failed'}
        $r.Dispose()
        Write-Output 'PASS Windows RichTextBox'
        """],check=True,env=dict(os.environ,MARKEXPORT_TEST_DIR=tmp))
        assert sample.read_bytes()==original
    finally:
        if win32event.WaitForSingleObject(p,0)!=0:win32process.TerminateProcess(p,0)
        win32event.WaitForSingleObject(p,5000)
