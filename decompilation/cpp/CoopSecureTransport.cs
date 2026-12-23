using System;
using System.IO;
using System.IO.Pipes;
using System.Net;
using System.Net.Sockets;
using System.Net.Security;
using System.Security.Authentication;
using System.Security.Cryptography;
using System.Security.Cryptography.X509Certificates;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using System.Diagnostics;
using System.Collections.Generic;
using System.Net.NetworkInformation;
using System.Xml;
// Who this helper is, shown in its file properties (antivirus engines distrust programs with no identity).
[assembly: System.Reflection.AssemblyTitle("Alien Trilogy: Enhanced Version co-op connection helper")]
[assembly: System.Reflection.AssemblyDescription("Encrypted (TLS) network link between players in co-op and multiplayer; started by the game.")]
[assembly: System.Reflection.AssemblyCompany("Atlantean / NobleElite")]
[assembly: System.Reflection.AssemblyProduct("Alien Trilogy: Enhanced Version")]
[assembly: System.Reflection.AssemblyCopyright("Copyright (c) 2026 Atlantean / NobleElite (MIT License)")]
[assembly: System.Reflection.AssemblyVersion("0.9.9.0")]
[assembly: System.Reflection.AssemblyFileVersion("0.9.9.0")]
// Windows SslStream/SChannel supplies TLS; game traffic never uses plaintext TCP.
class CoopSecureTransport {
 const uint Magic=0x504f4341;const int Maximum=8*1024*1024;
 static readonly string tracePath=Environment.GetEnvironmentVariable("TRILOGY_COOP_TRACE")=="1"?Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"coop_transport_debug_"+Process.GetCurrentProcess().Id+".log"):"";static readonly object traceLock=new object();
 static void Trace(string text){if(tracePath.Length==0)return;lock(traceLock){try{File.AppendAllText(tracePath,Environment.TickCount+" "+text+"\n");}catch{}}}
 static Stream pipe;static readonly object pipeWrite=new object();
 class Frame {public uint Type;public byte[] Bytes;}
 class Peer {public TcpClient Client;public SslStream Stream;}
 static Task Background(Action action){return Task.Factory.StartNew(action,CancellationToken.None,TaskCreationOptions.LongRunning,TaskScheduler.Default);}
 static byte[] ReadExact(Stream stream,int count){byte[] bytes=new byte[count];for(int at=0;at<count;){int n=stream.Read(bytes,at,count-at);if(n==0)throw new EndOfStreamException();at+=n;}return bytes;}
 static Frame ReadFrame(Stream stream,bool remote,bool host){Trace("read start "+stream.GetType().Name);byte[] header=ReadExact(stream,12);uint magic=BitConverter.ToUInt32(header,0),type=BitConverter.ToUInt32(header,4),length=BitConverter.ToUInt32(header,8);if(magic!=Magic||length>Maximum)throw new IOException("Invalid co-op frame");if(remote){if(type<1||type>6)throw new IOException("Invalid co-op message type");uint limit=type==3&&!host?(uint)Maximum:type==2&&host?64u:type==1?128u:type==4?32u:type==6&&!host?256u:0u;   /* 6 from a host: why a guest was turned away */if(length>limit)throw new IOException("Co-op message exceeds role limit");}Trace("read header "+stream.GetType().Name+" type="+type+" size="+length);var body=ReadExact(stream,(int)length);Trace("read done "+stream.GetType().Name+" type="+type);return new Frame{Type=type,Bytes=body};}
 static void WriteFrame(Stream stream,uint type,byte[] bytes){Trace("write start "+stream.GetType().Name+" type="+type+" size="+bytes.Length);byte[] packet=new byte[12+bytes.Length];Buffer.BlockCopy(BitConverter.GetBytes(Magic),0,packet,0,4);Buffer.BlockCopy(BitConverter.GetBytes(type),0,packet,4,4);Buffer.BlockCopy(BitConverter.GetBytes(bytes.Length),0,packet,8,4);Buffer.BlockCopy(bytes,0,packet,12,bytes.Length);stream.Write(packet,0,packet.Length);stream.Flush();Trace("write done "+stream.GetType().Name+" type="+type);}
 static void Notify(uint type,string text){lock(pipeWrite){WriteFrame(pipe,type,Encoding.UTF8.GetBytes(text));}}
 static bool Equal(byte[] a,byte[] b){int difference=a.Length^b.Length;for(int i=0;i<Math.Min(a.Length,b.Length);++i)difference|=a[i]^b[i];return difference==0;}
 static byte[] Hash(byte[] data){using(var sha=SHA256.Create())return sha.ComputeHash(data);}
 static Peer Host(int port){
  var rsa=new RSACng(2048);var request=new CertificateRequest("CN=AlienTrilogyCoop",rsa,HashAlgorithmName.SHA256,RSASignaturePadding.Pkcs1);var generated=request.CreateSelfSigned(DateTimeOffset.UtcNow.AddMinutes(-1),DateTimeOffset.UtcNow.AddDays(1));byte[] pfx=generated.Export(X509ContentType.Pfx);var certificate=new X509Certificate2(pfx,"",X509KeyStorageFlags.UserKeySet|X509KeyStorageFlags.Exportable);Array.Clear(pfx,0,pfx.Length);generated.Dispose();byte[] token=new byte[32];using(var rng=RandomNumberGenerator.Create())rng.GetBytes(token);byte[] invite=new byte[64];Buffer.BlockCopy(Hash(certificate.RawData),0,invite,0,32);Buffer.BlockCopy(token,0,invite,32,32);
  var listener=new TcpListener(IPAddress.Any,port);listener.Server.ExclusiveAddressUse=true;try{listener.Start(4);}catch(SocketException error){listener.Stop();if(error.SocketErrorCode==SocketError.AddressAlreadyInUse)throw new IOException("TCP port "+port+" is already in use. Choose another port in the co-op menu; your friend must use the same port.");throw;}activeListener=listener;if(upnpWanted)StartUpnp(port);Notify(101,Convert.ToBase64String(invite));Notify(100,"Waiting for a friend on TCP port "+port);var completion=new TaskCompletionSource<Peer>();var slots=new SemaphoreSlim(2);var attempts=new Dictionary<string,Tuple<DateTime,int>>();object gate=new object();int winner=0;
  Background(delegate {
   try{while(!completion.Task.IsCompleted){var socket=listener.AcceptTcpClient();string ip=((IPEndPoint)socket.Client.RemoteEndPoint).Address.ToString();bool allowed=false;lock(gate){Tuple<DateTime,int> value;if(!attempts.TryGetValue(ip,out value)||DateTime.UtcNow-value.Item1>TimeSpan.FromMinutes(1)){if(attempts.Count>=128)attempts.Clear();value=Tuple.Create(DateTime.UtcNow,0);}allowed=value.Item2<4;attempts[ip]=Tuple.Create(value.Item1,value.Item2+1);}if(!allowed||!slots.Wait(0)){socket.Close();continue;}
    Background(delegate {
     SslStream ssl=null;Timer timeout=null;bool accepted=false;
     try{socket.NoDelay=true;socket.ReceiveTimeout=5000;socket.SendTimeout=5000;timeout=new Timer(delegate{try{socket.Close();}catch{}},null,5000,Timeout.Infinite);ssl=new SslStream(socket.GetStream(),false);ssl.AuthenticateAsServer(certificate,false,SslProtocols.Tls12,false);if(!Equal(token,ReadExact(ssl,32)))throw new AuthenticationException("Invalid invitation");if(Interlocked.CompareExchange(ref winner,1,0)!=0)throw new IOException("Session full");ssl.WriteByte(1);ssl.Flush();timeout.Dispose();timeout=null;ssl.ReadTimeout=15000;ssl.WriteTimeout=5000;accepted=true;completion.TrySetResult(new Peer{Client=socket,Stream=ssl});listener.Stop();}
     catch(Exception rejected){Notify(100,"Rejected join: "+rejected.GetBaseException().Message);}
     finally{if(timeout!=null)timeout.Dispose();if(!accepted){if(ssl!=null)ssl.Dispose();socket.Close();}slots.Release();}
    });
   }}catch(Exception error){if(!completion.Task.IsCompleted)completion.TrySetException(error);}
  });
  return completion.Task.Result;
 }
 static Peer Join(string ip,int port,string code){byte[] invite=Convert.FromBase64String(code);if(invite.Length!=64)throw new AuthenticationException("Invitation must be the complete host code");byte[] expected=new byte[32],token=new byte[32];Buffer.BlockCopy(invite,0,expected,0,32);Buffer.BlockCopy(invite,32,token,0,32);IPAddress address;if(!IPAddress.TryParse(ip,out address)||address.AddressFamily!=AddressFamily.InterNetwork)throw new IOException("Enter a valid host IPv4 address");var socket=new TcpClient(AddressFamily.InterNetwork);Notify(100,"Connecting securely to "+ip+":"+port);var pending=socket.ConnectAsync(address,port);if(!pending.Wait(10000)){socket.Close();throw new IOException("Host unreachable: check public IP, TCP port forwarding and CGNAT");}socket.NoDelay=true;socket.ReceiveTimeout=5000;socket.SendTimeout=5000;var ssl=new SslStream(socket.GetStream(),false,delegate(object sender,X509Certificate cert,X509Chain chain,SslPolicyErrors errors){return cert!=null&&Equal(expected,Hash(cert.GetRawCertData()));});using(var timeout=new Timer(delegate{try{socket.Close();}catch{}},null,5000,Timeout.Infinite)){ssl.AuthenticateAsClient("AlienTrilogyCoop",null,SslProtocols.Tls12,false);ssl.Write(token,0,token.Length);ssl.Flush();if(ssl.ReadByte()!=1)throw new AuthenticationException("Host did not accept invitation");}ssl.ReadTimeout=15000;ssl.WriteTimeout=5000;return new Peer{Client=socket,Stream=ssl};}
 static void Relay(Peer peer,bool host){Notify(102,"Authenticated encrypted connection");var inbound=Background(delegate{for(;;){var frame=ReadFrame(peer.Stream,true,host);lock(pipeWrite)WriteFrame(pipe,frame.Type,frame.Bytes);}});var outbound=Background(delegate{for(;;){var frame=ReadFrame(pipe,false,host);if(frame.Type<1||frame.Type>6)throw new IOException("Invalid local co-op frame");WriteFrame(peer.Stream,frame.Type,frame.Bytes);}});int ended=Task.WaitAny(inbound,outbound);try{(ended==0?inbound:outbound).GetAwaiter().GetResult();}finally{peer.Client.Close();peer.Stream.Dispose();}}
 // ---- Multiplayer host (online Deathmatch, up to 7 guests on one invitation) ----
 // Each guest gets a slot 1-7. Frames to and from the game carry it in the type's second byte (type | slot << 8); slot 0
 // from the game goes to every guest. 104 and 105 tell the game a guest joined or left (the slot as text). One slow
 // guest can't hold up the others: each has its own send queue, and one that falls 64 frames behind is dropped.
 class Guest {public Peer Peer;public int Slot;public System.Collections.Concurrent.BlockingCollection<Frame> Queue=new System.Collections.Concurrent.BlockingCollection<Frame>(64);}
 static readonly object guestsLock=new object();static readonly Dictionary<int,Guest> guests=new Dictionary<int,Guest>();
 static void Drop(Guest guest,string why){bool removed;lock(guestsLock){Guest current;removed=guests.TryGetValue(guest.Slot,out current)&&current==guest;if(removed)guests.Remove(guest.Slot);}if(!removed)return;try{guest.Queue.CompleteAdding();}catch{}try{guest.Peer.Client.Close();guest.Peer.Stream.Dispose();}catch{}Trace("guest "+guest.Slot+" left: "+why);Notify(105,guest.Slot.ToString());}
 static void MultiHost(int port,int most){
  var rsa=new RSACng(2048);var request=new CertificateRequest("CN=AlienTrilogyCoop",rsa,HashAlgorithmName.SHA256,RSASignaturePadding.Pkcs1);var generated=request.CreateSelfSigned(DateTimeOffset.UtcNow.AddMinutes(-1),DateTimeOffset.UtcNow.AddDays(1));byte[] pfx=generated.Export(X509ContentType.Pfx);var certificate=new X509Certificate2(pfx,"",X509KeyStorageFlags.UserKeySet|X509KeyStorageFlags.Exportable);Array.Clear(pfx,0,pfx.Length);generated.Dispose();byte[] token=new byte[32];using(var rng=RandomNumberGenerator.Create())rng.GetBytes(token);byte[] invite=new byte[64];Buffer.BlockCopy(Hash(certificate.RawData),0,invite,0,32);Buffer.BlockCopy(token,0,invite,32,32);
  var listener=new TcpListener(IPAddress.Any,port);listener.Server.ExclusiveAddressUse=true;try{listener.Start(8);}catch(SocketException error){listener.Stop();if(error.SocketErrorCode==SocketError.AddressAlreadyInUse)throw new IOException("TCP port "+port+" is already in use. Choose another port; your friends must use the same port.");throw;}
  activeListener=listener;if(upnpWanted)StartUpnp(port);Notify(101,Convert.ToBase64String(invite));Notify(102,"Hosting on TCP port "+port+": waiting for players");
  var handshakes=new SemaphoreSlim(4);var attempts=new Dictionary<string,Tuple<DateTime,int>>();object gate=new object();
  Background(delegate {
   for(;;){var socket=listener.AcceptTcpClient();string ip=((IPEndPoint)socket.Client.RemoteEndPoint).Address.ToString();bool allowed=false;lock(gate){Tuple<DateTime,int> value;if(!attempts.TryGetValue(ip,out value)||DateTime.UtcNow-value.Item1>TimeSpan.FromMinutes(1)){if(attempts.Count>=128)attempts.Clear();value=Tuple.Create(DateTime.UtcNow,0);}allowed=value.Item2<8;attempts[ip]=Tuple.Create(value.Item1,value.Item2+1);}if(!allowed||!handshakes.Wait(0)){socket.Close();continue;}
    Background(delegate {
     SslStream ssl=null;Timer timeout=null;Guest guest=null;
     try{socket.NoDelay=true;socket.ReceiveTimeout=5000;socket.SendTimeout=5000;timeout=new Timer(delegate{try{socket.Close();}catch{}},null,5000,Timeout.Infinite);ssl=new SslStream(socket.GetStream(),false);ssl.AuthenticateAsServer(certificate,false,SslProtocols.Tls12,false);if(!Equal(token,ReadExact(ssl,32)))throw new AuthenticationException("Invalid invitation");
      lock(guestsLock){for(int slot=1;slot<=most;++slot)if(!guests.ContainsKey(slot)){guest=new Guest{Peer=new Peer{Client=socket,Stream=ssl},Slot=slot};guests[slot]=guest;break;}}
      if(guest==null)throw new IOException("Session full");
      ssl.WriteByte(1);ssl.Flush();timeout.Dispose();timeout=null;ssl.ReadTimeout=15000;ssl.WriteTimeout=5000;
     }catch(Exception rejected){Notify(100,"Rejected join: "+rejected.GetBaseException().Message);if(timeout!=null)timeout.Dispose();if(ssl!=null)ssl.Dispose();socket.Close();handshakes.Release();return;}
     handshakes.Release();Notify(104,guest.Slot.ToString());
     var sender=Background(delegate{try{foreach(var frame in guest.Queue.GetConsumingEnumerable())WriteFrame(guest.Peer.Stream,frame.Type,frame.Bytes);}catch(Exception error){Drop(guest,error.Message);}});
     try{for(;;){var frame=ReadFrame(guest.Peer.Stream,true,true);lock(pipeWrite)WriteFrame(pipe,frame.Type|((uint)guest.Slot<<8),frame.Bytes);}}catch(Exception error){Drop(guest,error.Message);}
    });
   }
  });
  for(;;){var frame=ReadFrame(pipe,false,true);uint type=frame.Type&255,slot=frame.Type>>8;if(type<1||type>6||slot>7)throw new IOException("Invalid local co-op frame");var out_=new Frame{Type=type,Bytes=frame.Bytes};List<Guest> targets=new List<Guest>();lock(guestsLock){foreach(var g in guests.Values)if(slot==0||g.Slot==slot)targets.Add(g);}foreach(var g in targets){if(!g.Queue.TryAdd(out_))Drop(g,"too far behind");}}
 }
 // ---- UPnP (v0.9.9): the host's TCP port opened on the router while hosting, and closed again ----
 // Discovery goes out through each network adapter with an IPv4 gateway (sent the default way, some routers never hear
 // it), to the SSDP group and to the gateway itself; only a device at that gateway's address is used. The mapping is
 // checked after it is made rather than trusting the reply (some routers answer after several seconds, or not at all),
 // asks for an hour (renewed every 20 minutes) and falls back to no time limit where the router insists. It carries
 // this session's own description and is deleted when hosting stops, the game closes the link, or the game exits -
 // and only while it is still ours. A port already forwarded to another device is left alone. Status 106 tells the
 // game: 'W' looking, 'O' open, 'F' not open (the text says why).
 static readonly object upnpLock=new object();static readonly ManualResetEvent upnpStop=new ManualResetEvent(false);
 static Uri upnpControl;static string upnpService,upnpLocal,upnpTag="";static int upnpPort;static bool upnpMapped,upnpWanted;
 static TcpListener activeListener;
 static void UpnpNotify(char state,string text){Trace("upnp "+state+" "+text);try{Notify(106,state+text);}catch{}}
 static bool PrivateV4(IPAddress a){byte[] b=a.GetAddressBytes();return b[0]==10||(b[0]==172&&b[1]>=16&&b[1]<=31)||(b[0]==192&&b[1]==168);}
 static bool SharedV4(IPAddress a){byte[] b=a.GetAddressBytes();return PrivateV4(a)||(b[0]==100&&b[1]>=64&&b[1]<=127)||b[0]==0||b[0]==127||(b[0]==169&&b[1]==254);}
 static List<Tuple<IPAddress,IPAddress>> Lans(){
  var list=new List<Tuple<IPAddress,IPAddress>>();
  foreach(var nic in NetworkInterface.GetAllNetworkInterfaces()){
   if(nic.OperationalStatus!=OperationalStatus.Up||nic.NetworkInterfaceType==NetworkInterfaceType.Loopback)continue;
   var props=nic.GetIPProperties();
   foreach(var g in props.GatewayAddresses){
    if(g.Address.AddressFamily!=AddressFamily.InterNetwork||!PrivateV4(g.Address))continue;
    foreach(var u in props.UnicastAddresses)if(u.Address.AddressFamily==AddressFamily.InterNetwork&&PrivateV4(u.Address))list.Add(Tuple.Create(u.Address,g.Address));
   }
  }
  return list;
 }
 static List<Uri> Discover(IPAddress local,IPAddress gateway){
  var found=new List<Uri>();
  using(var udp=new UdpClient(new IPEndPoint(local,0))){
   udp.Client.SetSocketOption(SocketOptionLevel.IP,SocketOptionName.MulticastInterface,local.GetAddressBytes());
   udp.Client.SetSocketOption(SocketOptionLevel.IP,SocketOptionName.MulticastTimeToLive,2);
   udp.Client.ReceiveTimeout=500;
   string[] targets={"urn:schemas-upnp-org:device:InternetGatewayDevice:1","urn:schemas-upnp-org:device:InternetGatewayDevice:2","urn:schemas-upnp-org:service:WANIPConnection:1","urn:schemas-upnp-org:service:WANIPConnection:2","urn:schemas-upnp-org:service:WANPPPConnection:1"};
   for(int round=0;round<2&&found.Count==0;++round){
    foreach(var st in targets){byte[] m=Encoding.ASCII.GetBytes("M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 2\r\nST: "+st+"\r\n\r\n");try{udp.Send(m,m.Length,new IPEndPoint(IPAddress.Parse("239.255.255.250"),1900));udp.Send(m,m.Length,new IPEndPoint(gateway,1900));}catch(SocketException){}}
    var until=DateTime.UtcNow.AddSeconds(3);
    while(DateTime.UtcNow<until){
     IPEndPoint from=null;byte[] reply;try{reply=udp.Receive(ref from);}catch(SocketException){continue;}
     if(from==null||!from.Address.Equals(gateway)||reply.Length>4096)continue;
     foreach(var line in Encoding.ASCII.GetString(reply).Split('\n')){
      int colon=line.IndexOf(':');if(colon<0||!line.Substring(0,colon).Trim().Equals("LOCATION",StringComparison.OrdinalIgnoreCase))continue;
      Uri uri;if(Uri.TryCreate(line.Substring(colon+1).Trim(),UriKind.Absolute,out uri)&&uri.Scheme=="http"&&uri.Host==gateway.ToString()&&uri.UserInfo.Length==0&&!found.Contains(uri))found.Add(uri);
     }
    }
   }
  }
  return found;
 }
 static string UpnpHttp(Uri uri,string action,string body,int timeout,out int status){
  status=0;
  try{
   var req=(HttpWebRequest)WebRequest.Create(uri);req.Proxy=null;req.AllowAutoRedirect=false;req.Timeout=timeout;req.ReadWriteTimeout=timeout;req.KeepAlive=false;
   if(body!=null){req.Method="POST";req.ContentType="text/xml; charset=\"utf-8\"";req.Headers.Add("SOAPAction","\""+action+"\"");byte[] b=Encoding.UTF8.GetBytes(body);req.ContentLength=b.Length;using(var st=req.GetRequestStream())st.Write(b,0,b.Length);}
   HttpWebResponse response;
   try{response=(HttpWebResponse)req.GetResponse();}catch(WebException e){if(e.Response==null)return "";response=(HttpWebResponse)e.Response;}
   using(response)using(var st=response.GetResponseStream())using(var ms=new MemoryStream()){byte[] b=new byte[4096];int n;while((n=st.Read(b,0,b.Length))>0){if(ms.Length+n>262144)return "";ms.Write(b,0,n);}status=(int)response.StatusCode;return Encoding.UTF8.GetString(ms.ToArray());}
  }catch(WebException){status=0;return "";}catch(IOException){status=0;return "";}
 }
 static XmlDocument UpnpXml(string text){var settings=new XmlReaderSettings{DtdProcessing=DtdProcessing.Prohibit,XmlResolver=null,MaxCharactersInDocument=262144};var doc=new XmlDocument{XmlResolver=null};using(var r=XmlReader.Create(new StringReader(text),settings))doc.Load(r);return doc;}
 static string UpnpValue(XmlNode n,string name){var x=n.SelectSingleNode(".//*[local-name()='"+name+"']");return x==null?"":x.InnerText.Trim();}
 static bool UpnpService(Uri location,IPAddress gateway,out Uri control,out string service){
  control=null;service=null;int status;string text=UpnpHttp(location,null,null,5000,out status);if(status!=200)return false;
  var doc=UpnpXml(text);Uri basis=location,b;string baseText=UpnpValue(doc,"URLBase");if(baseText.Length>0&&Uri.TryCreate(baseText,UriKind.Absolute,out b))basis=b;
  foreach(XmlNode node in doc.SelectNodes("//*[local-name()='service']")){
   string type=UpnpValue(node,"serviceType");
   if(!type.StartsWith("urn:schemas-upnp-org:service:WANIPConnection:")&&!type.StartsWith("urn:schemas-upnp-org:service:WANPPPConnection:"))continue;
   Uri c;if(!Uri.TryCreate(basis,UpnpValue(node,"controlURL"),out c)||c.Scheme!="http"||c.Host!=gateway.ToString()||c.UserInfo.Length!=0)continue;
   control=c;service=type;if(type.Contains("WANIPConnection"))return true;   // an IP connection before a PPP one
  }
  return control!=null;
 }
 // 0 done, a UPnP error code, or -1 for no (readable) answer.
 static int UpnpCall(string action,string args,int timeout,out XmlDocument reply){
  reply=null;Uri control;string service;lock(upnpLock){control=upnpControl;service=upnpService;}if(control==null)return -1;
  string body="<?xml version=\"1.0\"?><s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:"+action+" xmlns:u=\""+service+"\">"+args+"</u:"+action+"></s:Body></s:Envelope>";
  int status;string text=UpnpHttp(control,service+"#"+action,body,timeout,out status);if(status==0)return -1;
  try{reply=UpnpXml(text);}catch{return status==200?0:-1;}
  if(status==200)return 0;int code;return int.TryParse(UpnpValue(reply,"errorCode"),out code)?code:-1;
 }
 static string UpnpSpec(int port){return "<NewRemoteHost></NewRemoteHost><NewExternalPort>"+port+"</NewExternalPort><NewProtocol>TCP</NewProtocol>";}
 // Who the router forwards the port to: {client, description}; null for nobody; {"?",""} when it didn't answer.
 static string[] UpnpEntry(int port,int timeout){XmlDocument r;int e=UpnpCall("GetSpecificPortMappingEntry",UpnpSpec(port),timeout,out r);if(e==-1)return new[]{"?",""};if(e!=0||r==null)return null;return new[]{UpnpValue(r,"NewInternalClient"),UpnpValue(r,"NewPortMappingDescription")};}
 static int UpnpAdd(int port,int lease){XmlDocument r;return UpnpCall("AddPortMapping",UpnpSpec(port)+"<NewInternalPort>"+port+"</NewInternalPort><NewInternalClient>"+upnpLocal+"</NewInternalClient><NewEnabled>1</NewEnabled><NewPortMappingDescription>"+upnpTag+"</NewPortMappingDescription><NewLeaseDuration>"+lease+"</NewLeaseDuration>",15000,out r);}
 static void StartUpnp(int port){
  upnpPort=port;upnpTag="Alien Trilogy "+Guid.NewGuid().ToString("N").Substring(0,8);
  Background(delegate{
   try{
    UpnpNotify('W',"Router: opening TCP port "+port+" with UPnP...");
    bool any=false;string why="";
    foreach(var lan in Lans()){
     foreach(var location in Discover(lan.Item1,lan.Item2)){
      if(upnpStop.WaitOne(0))return;
      Uri control;string service;try{if(!UpnpService(location,lan.Item2,out control,out service))continue;}catch{continue;}
      any=true;lock(upnpLock){upnpControl=control;upnpService=service;upnpLocal=lan.Item1.ToString();}
      if(UpnpMap(port,ref why))return;
     }
    }
    UpnpNotify('F',any?why:"Router: no UPnP found. Turn UPnP on in the router, or forward TCP port "+port+" to this PC by hand.");
   }catch(Exception e){UpnpNotify('F',"Router: UPnP failed ("+e.GetBaseException().Message+"). Forward TCP port "+port+" to this PC by hand.");}
  });
 }
 static bool UpnpMap(int port,ref string why){
  var before=UpnpEntry(port,15000);
  if(before!=null&&before[0]!="?"&&before[0]!=upnpLocal){UpnpNotify('F',"Router: TCP port "+port+" is already forwarded to another device ("+before[0]+"). Choose another port.");return true;}
  int lease=3600,error=UpnpAdd(port,lease);
  if(error==725){lease=0;error=UpnpAdd(port,0);}   // OnlyPermanentLeasesSupported
  if(upnpStop.WaitOne(0))return true;
  var after=UpnpEntry(port,15000);   // checked, not trusted
  if(after==null||after[0]!=upnpLocal||after[1]!=upnpTag){why="Router: UPnP did not open TCP port "+port+(error>0?" (router error "+error+")":"")+". Forward it to this PC by hand.";return false;}
  lock(upnpLock)upnpMapped=true;
  if(upnpStop.WaitOne(0)){CloseUpnp();return true;}
  XmlDocument r;string external=UpnpCall("GetExternalIPAddress","",15000,out r)==0&&r!=null?UpnpValue(r,"NewExternalIPAddress"):"";IPAddress address;
  bool shared=IPAddress.TryParse(external,out address)&&address.AddressFamily==AddressFamily.InterNetwork&&SharedV4(address);
  UpnpNotify('O',"Router: TCP port "+port+" opened automatically (UPnP)."+(shared?" Your internet connection is shared (CGNAT), so friends may still not reach you.":address!=null?" Your public IP: "+external:""));
  int renew=lease;
  Background(delegate{for(;;){if(upnpStop.WaitOne(TimeSpan.FromMinutes(20)))return;lock(upnpLock){if(!upnpMapped)return;}if(renew>0)UpnpAdd(port,renew);}});
  return true;
 }
 // Hosting is over: the port mapping goes, if it is still this session's.
 static void CloseUpnp(){
  upnpStop.Set();
  lock(upnpLock){if(!upnpMapped)return;upnpMapped=false;}
  try{var now=UpnpEntry(upnpPort,6000);if(now!=null&&(now[0]=="?"||(now[0]==upnpLocal&&now[1]==upnpTag))){XmlDocument r;UpnpCall("DeletePortMapping",UpnpSpec(upnpPort),6000,out r);Trace("upnp closed");}}catch{}
 }
 [System.Runtime.InteropServices.DllImport("kernel32.dll",SetLastError=true)] static extern bool PeekNamedPipe(Microsoft.Win32.SafeHandles.SafePipeHandle pipe,IntPtr buffer,uint size,IntPtr read,IntPtr available,IntPtr left);
 // The game went (closed the link, or exited): stop listening, close the router port, and go.
 static void Quit(){try{var l=activeListener;if(l!=null)l.Stop();}catch{}CloseUpnp();Environment.Exit(0);}
 static int Main(string[] args){ThreadPool.SetMinThreads(16,16);try{if(args.Length!=2)return 2;int pid=int.Parse(args[1]);Background(delegate{for(;;){Thread.Sleep(500);try{if(Process.GetProcessById(pid).HasExited)Quit();}catch{Quit();}var link=pipe as NamedPipeClientStream;try{if(link!=null&&link.IsConnected&&!PeekNamedPipe(link.SafePipeHandle,IntPtr.Zero,0,IntPtr.Zero,IntPtr.Zero,IntPtr.Zero))Quit();}catch{Quit();}}});using(var local=new NamedPipeClientStream(".",args[0],PipeDirection.InOut,PipeOptions.Asynchronous)){local.Connect(5000);pipe=local;var config=ReadFrame(pipe,false,false);if(config.Type!=200||config.Bytes.Length>512)throw new IOException("Invalid transport configuration");string[] parts=Encoding.UTF8.GetString(config.Bytes).Split('|');int port;bool host=parts[0]=="H";upnpWanted=parts.Length==4&&(parts[0]=="H"||parts[0]=="M")&&parts[3]=="U";if(parts.Length==4&&parts[0]=="M"){int most;if(!int.TryParse(parts[2],out port)||port<1||port>65535||!int.TryParse(parts[1],out most)||most<1||most>7)throw new IOException("Invalid multiplayer host configuration");try{MultiHost(port,most);}catch(Exception error){try{Notify(103,"Hosting failed: "+error.GetBaseException().Message);}catch{}Thread.Sleep(200);}finally{CloseUpnp();}return 0;}if(parts.Length!=4||!int.TryParse(parts[2],out port)||port<1||port>65535)throw new IOException("Invalid host port");try{Relay(host?Host(port):Join(parts[1],port,parts[3]),host);Notify(103,"The other player disconnected");}catch(Exception error){try{Notify(103,"Secure connection failed: "+error.GetBaseException().Message);}catch{}Thread.Sleep(200);}finally{CloseUpnp();}}return 0;}catch{return 1;}}
}
