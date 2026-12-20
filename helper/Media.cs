using System;
using System.IO;
using System.Management;
using System.Runtime.InteropServices;
using System.Security.AccessControl;
using System.Security.Principal;
using System.Threading;
using System.Windows.Forms;
sealed class Shortcuts : Form {
    static readonly int[] Index={0,1,6,7,8,9,10,11};
    static readonly byte[] Keys={0,0,0xb1,0xb3,0xb0,0xad,0xae,0xaf};
    readonly EventWaitHandle[] events=new EventWaitHandle[Index.Length];
    readonly TimerAdapter timer;
    readonly Label label=new Label{Dock=DockStyle.Fill};
    [DllImport("user32")] static extern void keybd_event(byte key,byte scan,uint flags,UIntPtr extra);
    Shortcuts() {
        Text="A1644 media and brightness"; Width=430; Height=105;
        Controls.Add(label);
        var security=new EventWaitHandleSecurity();
        foreach(var sid in new[]{WellKnownSidType.LocalServiceSid,WellKnownSidType.LocalSystemSid,WellKnownSidType.BuiltinAdministratorsSid,WellKnownSidType.BuiltinUsersSid}){
            var rights=sid==WellKnownSidType.BuiltinUsersSid?EventWaitHandleRights.Synchronize|EventWaitHandleRights.Modify:EventWaitHandleRights.FullControl;
            security.AddAccessRule(new EventWaitHandleAccessRule(new SecurityIdentifier(sid,null),rights,AccessControlType.Allow));
        }
        security.AddAccessRule(new EventWaitHandleAccessRule(WindowsIdentity.GetCurrent().User,EventWaitHandleRights.FullControl,AccessControlType.Allow));
        for(int i=0;i<events.Length;i++){
            bool created;
            events[i]=new EventWaitHandle(false,EventResetMode.AutoReset,@"Global\A1644Sandbox.Media."+(char)('A'+Index[i]),out created,security);
        }
        label.Text="A1644 media helper ready";
        timer=new TimerAdapter(Poll);
    }
    void Poll(){
        for(int i=0;i<events.Length;i++){
            if(!events[i].WaitOne(0))continue;
            try {
                if(i<2) ChangeBrightness(i==0?-10:10);
                else {keybd_event(Keys[i],0,1,UIntPtr.Zero);keybd_event(Keys[i],0,3,UIntPtr.Zero);label.Text=((System.Windows.Forms.Keys)Keys[i]).ToString();}
            } catch(Exception ex){label.Text=ex.Message;Log(ex);}
        }
    }
    void ChangeBrightness(int delta){
        using(var query=new ManagementObjectSearcher(@"root\wmi","SELECT * FROM WmiMonitorBrightness WHERE Active=TRUE"))
        using(var methods=new ManagementObjectSearcher(@"root\wmi","SELECT * FROM WmiMonitorBrightnessMethods WHERE Active=TRUE")){
            foreach(ManagementObject brightness in query.Get())using(brightness){
                foreach(ManagementObject target in methods.Get())using(target){
                    if(!String.Equals((string)brightness["InstanceName"],(string)target["InstanceName"],StringComparison.OrdinalIgnoreCase)) continue;
                    byte value=(byte)Math.Max(0,Math.Min(100,Convert.ToInt32(brightness["CurrentBrightness"])+delta));
                    uint result=Convert.ToUInt32(target.InvokeMethod("WmiSetBrightness",new object[]{(uint)0,value}));
                    if(result!=0)throw new InvalidOperationException("Brightness operation returned "+result);
                    label.Text="Brightness "+value+"%";
                    return;
                }
            }
        }
        throw new InvalidOperationException("No supported active internal display");
    }
    static void Log(Exception ex){File.AppendAllText(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"shortcuts.log"),ex+Environment.NewLine);}
    protected override void OnFormClosed(FormClosedEventArgs e){timer.Dispose();foreach(var item in events)item.Dispose();base.OnFormClosed(e);}
    [STAThread] static void Main(){try{Application.EnableVisualStyles();Application.Run(new Shortcuts());}catch(Exception ex){Log(ex);MessageBox.Show(ex.Message,"A1644 media helper");}}
    sealed class TimerAdapter : System.Windows.Forms.Timer {
        public TimerAdapter(Action callback){Interval=35;Tick+=delegate{callback();};Start();}
    }
}
