// A standalone program or a batch of private guest tasks. Compiler errors must
// not look like a successful expected Til panic; report the exception and status.
U0 GuestPutChars(U64 ch)
{
  OutU8(0xE9,ch);
  PutChars(ch);
}
#define PutChars GuestPutChars

U0 GuestReport(U8 *text)
{
  while (*text)
    OutU8(0xE9,*text++);
}

Bool guest_input_ready=FALSE;
U0 GuestInputReady()
{
  if (!guest_input_ready) {
    guest_input_ready=TRUE;
    GuestReport("TILTEST:INPUT\n");
  }
}

// The PS/2 driver drops a packet whose bytes arrive more than 1/8s apart,
// which a loaded TCG host can cause. Each frame reports the raw mouse state
// when it changed, so the host driver sees every monitor mouse command land
// and resends a lost one. run_guest drops these lines before comparing.
I64 guest_mouse_last[6];
Bool guest_mouse_reported=FALSE;
U0 GuestMouseReport()
{
  I64 now[6],i;
  Bool changed=!guest_mouse_reported;
  now[0]=ms_hard.prescale.x; now[1]=ms_hard.prescale.y; now[2]=ms_hard.prescale.z;
  now[3]=ms_hard.bttns[0]; now[4]=ms_hard.bttns[1]; now[5]=ms_hard.bttns[2];
  for (i=0;i<6;i++)
    if (now[i]!=guest_mouse_last[i]) changed=TRUE;
  if (changed) {
    guest_mouse_reported=TRUE;
    MemCpy(guest_mouse_last,now,sizeof(now));
    U8 *line=MStrPrint("TILTEST:MS %d %d %d %d %d %d\n",now[0],now[1],now[2],now[3],now[4],now[5]);
    GuestReport(line);
    Free(line);
  }
}

U0 GuestSaveDiagnostics()
{
  I64 size;
  U8 *body=DocSave(DocPut,&size);
  U8 *padded=CAlloc((size+BLK_SIZE-1)/BLK_SIZE*BLK_SIZE);
  MemCpy(padded,body,size);
  FileWrite("C:/Home/ERROR.LOG",padded,size);
  Free(padded);
  Free(body);
}

class GuestCaseResult {
  U8 *path;
  I64 status;
};

U0 GuestCaseTask(U8 *data)
{
  GuestCaseResult *result=data;
  Cd("C:/Home");
  DocTermNew;
  try {
    ExeFile2(result->path);
    result->status=33;
  } catch {
    if (Fs->except_ch=='TILPANIC')
      result->status=35;
    else
      result->status=37;
    GuestSaveDiagnostics;
    Fs->catch_except=TRUE;
  }
}

U0 GuestRunCase(U8 *name,U8 *path,I64 expected_status)
{
  // ExeFile2 accepts a missing include as an empty program. A missing staged
  // input is a harness failure, even when this case expects a compiler error.
  if (!FileFind(path,NULL,FUF_JUST_FILES))
    throw('BADCASE');
  GuestCaseResult result;
  result.path=path;
  result.status=0;
  GuestReport("TILCASE:"); GuestReport(name); GuestReport(":BEGIN\n");
  CTask *task=Spawn(&GuestCaseTask,&result,"Til test",,Fs);
  F64 deadline=tS+120;
  while (TaskValidate(task) && tS<deadline)
    Sleep(1);
  if (TaskValidate(task)) {
    Kill(task);
    GuestReport("TILCASE:"); GuestReport(name); GuestReport(":TIMEOUT\n");
    OutU32(0xF4,0x12);
  }
  GuestReport("TILCASE:"); GuestReport(name);
  if (result.status==33) GuestReport(":PASS\n");
  else if (result.status==35) GuestReport(":PANIC\n");
  else GuestReport(":ERROR\n");
  if (result.status!=expected_status)
    OutU32(0xF4,0x12);
}

Cd("C:/Home");
GuestReport("TILTEST:BEGIN\n");
try {
  ExeFile2("TILTEST.HC");
  GuestReport("TILTEST:PASS\n");
  OutU32(0xF4,0x10);
} catch {
  if (Fs->except_ch=='TILPANIC') {
    GuestReport("TILTEST:PANIC\n");
    OutU32(0xF4,0x11);
  } else {
    GuestReport("TILTEST:ERROR\n");
    GuestSaveDiagnostics;
    OutU32(0xF4,0x12);
  }
  Fs->catch_except=TRUE;
}
