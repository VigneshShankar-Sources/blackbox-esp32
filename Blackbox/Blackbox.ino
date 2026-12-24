#include <WiFi.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <DHT.h>
#include <time.h>
#include "dashboard.h"
#include "room.h"

constexpr int CLK_PIN=32, DT_PIN=33, SW_PIN=25;
volatile int32_t dialTicks=0;
volatile uint8_t prevAB=0;
DRAM_ATTR static const int8_t turns[16]={0,-1,1,0,1,0,0,-1,-1,0,0,1,0,1,-1,0};
void IRAM_ATTR rotateDial(){
  uint8_t ab=(digitalRead(CLK_PIN)<<1)|digitalRead(DT_PIN);
  dialTicks+=turns[prevAB*4+ab];
  prevAB=ab;
}
String commands;
uint32_t sequenceId=0, bootId=0;
void emitDial(char command){
  commands+=command;sequenceId++;
  if(commands.length()>64)commands.remove(0,1);
}
void serviceDial(){
  static int32_t handled=0;
  int32_t pos=dialTicks;
  while(pos-handled>=4){handled+=4;emitDial('>');}
  while(pos-handled<=-4){handled-=4;emitDial('<');}
  static bool raw=false,stable=false,held=false;
  static uint32_t changeAt=0,pressedAt=0;
  uint32_t ms=millis();
  bool down=digitalRead(SW_PIN)==LOW;
  if(raw!=down){raw=down;changeAt=ms;}
  if(raw!=stable && ms-changeAt>=30){
    stable=raw;
    if(stable){pressedAt=ms;held=false;}
    else if(!held)emitDial('M');
  }
  if(stable && !held && ms-pressedAt>=850){held=true;emitDial('L');}
}

#include <Preferences.h>
#include <esp_partition.h>
Preferences prefs;
String ssid, pass, apKey;
bool ap=false;
bool blankFS(){
  auto part=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_SPIFFS,"spiffs");
  if(!part) return false;
  uint8_t buf[512];
  for(size_t i=0;i<part->size;i+=sizeof(buf)){
    if(esp_partition_read(part,i,buf,sizeof(buf))!=ESP_OK) return false;
    for(auto v:buf) if(v!=255) return false;
  }
  return true;
}
constexpr int OFFSET_MIN = 330; // India. Change for your local UTC offset.
constexpr bool FORMAT_IF_FAILED = false;
constexpr int MIC_PIN = 27;
constexpr int ACTIVE = HIGH; // observed idle LOW
constexpr bool USE_MIC = true;
DHT dht(4, DHT22);
WebServer web(80);
volatile uint32_t edges=0;
void IRAM_ATTR heard(){ ++edges; }
uint32_t prior=0, binAt=0, lastNoise=0, burstAt=0, peakAt=0;
constexpr uint32_t MIN_PEAK=48;
uint32_t peak=0, accepted=0, threshold=MIN_PEAK;
uint32_t burstPeak=0, lastAcceptedPeak=0, lastRejectedPeak=0;
bool candidate=false;
float floorRate=0;
float tempC=NAN, rh=NAN;
bool mounted=false, saved=false, online=false;
uint32_t readAt=0, logAt=0, soundAt=0, retryAt=0, revision=0;
bool firstRead=true, firstLog=true, hasSound=false, synced=false;
String stamp(){
  time_t now=time(nullptr);
  if(now<1700000000) return String("uptime-")+String(millis()/1000);
  struct tm local;
  localtime_r(&now,&local);
  char buf[24];
  strftime(buf,sizeof(buf),"%Y-%m-%d %H:%M:%S",&local);
  return String(buf);
}
String valueOf(float v){return isnan(v)?String(""):String(v,1);}
struct HourDay { int32_t day; uint32_t count; float t,h; };
HourDay profile[24][8]={};
bool dnaOK=true,claps=true,focus=false,armed=false;
uint32_t started=0,firstClap=0,noiseTimes[4]={},noiseCount=0;
constexpr uint32_t SESSION_MS=1500000;
String focusState="Ready",notes[10];
uint32_t muteUntil[5]={};
bool muted[5]={};
float refT=NAN,refH=NAN;
int daysSeen=0,hourNow=-1;
uint32_t lastClimate=0,minuteCount=0;
float oldT[5],oldH[5];
uint32_t oldAt[5];
String hourPath(int h){return String("/dna")+String(h)+".bin";}
void dnaLoad(){
  claps=prefs.getBool("claps",true);
  dnaOK=mounted;
  if(!mounted)return;
  for(int h=0;h<24;h++){
    if(!LittleFS.exists(hourPath(h)))continue;
    File f=LittleFS.open(hourPath(h),"r");
    if(!f || f.size()!=sizeof(profile[h]) || f.read((uint8_t*)profile[h],sizeof(profile[h]))!=sizeof(profile[h])){
      memset(profile[h],0,sizeof(profile[h]));dnaOK=false;
    }
  }
  if(LittleFS.exists("/alerts.txt")){
    File f=LittleFS.open("/alerts.txt","r");
    for(int i=0;i<10&&f.available();i++)notes[i]=f.readStringUntil('\n');
  }
}
void notice(int type,String msg){
  uint32_t ms=millis();
  if(muted[type] && (int32_t)(ms-muteUntil[type])<0)return;
  muted[type]=true;muteUntil[type]=ms+600000;
  for(int i=9;i>0;i--)notes[i]=notes[i-1];
  notes[0]=stamp()+"  "+msg;
  if(!mounted)return;
  File f=LittleFS.open("/alerts.txt","w");
  if(!f){dnaOK=false;return;}
  for(int i=0;i<10 && notes[i].length();i++)if(!f.print(notes[i]+"\n"))dnaOK=false;
}
void baseline(bool learn){
  time_t utc=time(nullptr);
  if(utc<1700000000)return;
  int32_t local=utc+OFFSET_MIN*60, day=local/86400;
  int h=(local/3600)%24;
  hourNow=h;
  float t=0,r=0;
  daysSeen=0;
  for(auto &v:profile[h]){
    if(v.day>=day || day-v.day>7 || v.count<3)continue;
    t+=v.t;r+=v.h;daysSeen++;
  }
  refT=daysSeen>=3?t/daysSeen:NAN;refH=daysSeen>=3?r/daysSeen:NAN;
  if(!learn||!isfinite(tempC)||!isfinite(rh))return;
  if(daysSeen>=3){
    if(fabsf(tempC-refT)>=3)notice(3,"Temperature vs usual hour: "+String(tempC-refT,1)+" C");
    if(fabsf(rh-refH)>=12)notice(4,"Humidity vs usual hour: "+String(rh-refH,1)+" points");
  }
  auto &v=profile[h][day%8];
  if(v.day!=day)v={day,0,0,0};
  v.count++;v.t+=(tempC-v.t)/v.count;v.h+=(rh-v.h)/v.count;
  if(!mounted)return;
  File f=LittleFS.open(hourPath(h),"w");
  if(!f||f.write((uint8_t*)profile[h],sizeof(profile[h]))!=sizeof(profile[h]))dnaOK=false;
}
void climateCheck(uint32_t ms){
  if(minuteCount && ms-lastClimate<60000)return;
  if(!isfinite(tempC)||!isfinite(rh))return;
  lastClimate=ms;
  int i=minuteCount%5;
  if(minuteCount>=5 && ms-oldAt[i]<=330000){
    float dt=tempC-oldT[i],dh=rh-oldH[i];
    if(fabsf(dt)>=2)notice(0,"Temperature change in 5 min: "+String(dt,1)+" C");
    if(fabsf(dh)>=10)notice(1,"Humidity change in 5 min: "+String(dh,1)+" points");
  }
  oldAt[i]=ms;oldT[i]=tempC;oldH[i]=rh;minuteCount++;
}
void beginFocus(uint32_t ms,String source){
  armed=false;focus=true;started=ms;focusState=source;
}
void soundAction(uint32_t ms){
  noiseTimes[noiseCount%4]=ms;noiseCount++;
  if(noiseCount>=4&&ms-noiseTimes[noiseCount%4]<=60000)notice(2,"4 sound events within 60 seconds");
  if(!claps||focus)return;
  if(armed && ms-firstClap>=3000 && ms-firstClap<=5000){
    beginFocus(ms,"Started by sound");return;
  }
  firstClap=ms;armed=true;
}
void updateFocus(uint32_t ms){
  if(focus && ms-started>=SESSION_MS){focus=false;focusState="Session complete";}
  if(armed && ms-firstClap>5000)armed=false;
  for(int i=0;i<5;i++)if(muted[i]&&(int32_t)(ms-muteUntil[i])>=0)muted[i]=false;
}
void dnaStatus(){
  baseline(false);
  uint32_t ms=millis();updateFocus(ms);
  String out=String(daysSeen)+","+valueOf(refT)+","+valueOf(refH)+","+String(hourNow)+","+String(claps?1:0)+","+String(focus?(SESSION_MS-(ms-started)+999)/1000:0)+","+focusState+","+(dnaOK?"OK":"Check storage")+","+String(armed?1:0);
  for(int i=0;i<10&&notes[i].length();i++)out+="\n"+notes[i];
  web.sendHeader("Cache-Control","no-store");
  web.send(200,"text/plain",out);
}
void dnaControl(){
  if(web.header("X-Blackbox")!="focus" || !web.hasArg("plain") || web.arg("plain").length()>12){web.send(400);return;}
  String a=web.arg("plain");
  if(a=="start"){if(!focus)beginFocus(millis(),"Started on dashboard");}
  else if(a=="stop"){focus=false;armed=false;focusState="Ready";}
  else if(a=="enable"||a=="disable"){
    claps=a=="enable";armed=false;prefs.putBool("claps",claps);
  }else{web.send(400);return;}
  dnaStatus();
}

void recordRow(const char* type){
  String row=stamp()+","+type+","+valueOf(tempC)+","+valueOf(rh)+"\n";
  Serial.print(row);
  saved=false;
  if(!mounted) return;
  File f=LittleFS.open("/current.csv","a");
  if(!f) return;
  if(f.size()>=32768){
    f.close();
    if(LittleFS.exists("/previous.csv") && !LittleFS.remove("/previous.csv")) return;
    if(!LittleFS.rename("/current.csv","/previous.csv")) return;
    f=LittleFS.open("/current.csv","a");
    if(!f) return;
  }
  saved=f.print(row)==row.length();
  f.close();
  revision++;
}
void history(){
  web.sendHeader("Cache-Control","no-store");
  web.setContentLength(CONTENT_LENGTH_UNKNOWN);
  web.send(200,"text/csv","");
  web.sendContent("local_time,event,temp_C,humidity_pct\n");
  for(const char* name : {"/previous.csv","/current.csv"}){
    if(!mounted || !LittleFS.exists(name)) continue;
    File f=LittleFS.open(name,"r");
    char buf[1024];
    while(f && f.available()){
      size_t n=f.read((uint8_t*)buf,sizeof(buf));
      if(!n) break;
      web.sendContent(buf,n);
    }
    f.close();
  }
  web.sendContent("");
}
void statusPage(){
  String s=stamp()+","+valueOf(tempC)+","+valueOf(rh)+","+String(millis()/1000)+","+String(revision)+","+(saved?"OK":"ERROR")+","+(hasSound && millis()-soundAt<3000?"Detected":"Quiet");
  web.sendHeader("Cache-Control","no-store");
  s+=","+String(accepted)+","+String(peak)+","+String(threshold)+","+String(edges)+","+(millis()-lastNoise>=1100?"Ready":"Busy");
  s+=","+String(lastAcceptedPeak)+","+String(lastRejectedPeak);
  web.send(200,"text/plain",s);
}
void listenRoom(uint32_t now){
  uint32_t dt=now-binAt;
  if(dt<100) return;
  uint32_t total=edges, n=total-prior;
  prior=total; binAt=now;
  uint32_t rate=(uint32_t)(n*100.0f/dt+0.5f);
  if(now-peakAt>2500){peak=0;peakAt=now;}
  if(rate>peak) peak=rate;
  threshold=MIN_PEAK+(uint32_t)(min(floorRate,8.0f)*2.0f);
  if(now<8000 || dt>350){
    candidate=false;lastNoise=now;
    floorRate+=0.10f*(rate-floorRate);
    return;
  }
  if(rate>1){
    if(!candidate && now-lastNoise>=1100 && (!hasSound || now-soundAt>=1800)){
      candidate=true;burstAt=now;burstPeak=0;
    }
    if(candidate && rate>burstPeak) burstPeak=rate;
    lastNoise=now;
  }
  if(candidate){
    if(lastNoise-burstAt>210){
      candidate=false;lastRejectedPeak=burstPeak;
    }else if(now-lastNoise>=600){
      candidate=false;
      if(burstPeak>=threshold){
        lastAcceptedPeak=burstPeak;hasSound=true;soundAt=now;accepted++;
        recordRow("sound");soundAction(now);
      }else lastRejectedPeak=burstPeak;
    }
  }
  if(!candidate) floorRate+=0.035f*(rate-floorRate);
}
void setup(){
  Serial.begin(115200);
  pinMode(CLK_PIN,INPUT_PULLUP);pinMode(DT_PIN,INPUT_PULLUP);pinMode(SW_PIN,INPUT_PULLUP);
  prevAB=(digitalRead(CLK_PIN)<<1)|digitalRead(DT_PIN);
  attachInterrupt(CLK_PIN,rotateDial,CHANGE);
  attachInterrupt(DT_PIN,rotateDial,CHANGE);
  dht.begin();
  pinMode(MIC_PIN,INPUT_PULLUP);
  mounted=LittleFS.begin(FORMAT_IF_FAILED || blankFS());
  if(!mounted) Serial.println("Storage unavailable. See Start guide.");
  prefs.begin("roomwifi",false);dnaLoad();
  ssid=prefs.getString("ssid","");
  pass=prefs.getString("pass","");
  apKey=prefs.getString("key","");
  WiFi.mode(WIFI_AP_STA);
  bootId=esp_random();
  if(!apKey.length()){
    char key[17];
    snprintf(key,sizeof(key),"%08lx%08lx",(unsigned long)esp_random(),(unsigned long)esp_random());
    apKey=key; prefs.putString("key",apKey);
  }
  if(ssid.length()) WiFi.begin(ssid.c_str(),pass.c_str());
  WiFi.setAutoReconnect(true);
  configTime(OFFSET_MIN*60,0,"pool.ntp.org","time.google.com");
  web.on("/",[](){web.send_P(200,"text/html; charset=utf-8",PAGE);});
  web.on("/live",statusPage);web.on("/dna",HTTP_GET,dnaStatus);web.on("/control",HTTP_POST,dnaControl);
  web.on("/room",[](){web.send_P(200,"text/html; charset=utf-8",ROOM_PAGE);});
  web.on("/dial",[](){
    web.sendHeader("Cache-Control","no-store");
    web.send(200,"text/plain",String(bootId)+","+String(sequenceId)+","+commands);
  });
  web.on("/history.csv",history);
  web.on("/setup",HTTP_GET,[](){
    if(!ap || web.client().localIP()!=WiFi.softAPIP()){web.send(403);return;}
    web.send(200,"text/html","<meta name=viewport content='width=device-width,initial-scale=1'><style>body{font:20px system-ui;margin:8%}input,button{font:inherit;margin:10px;padding:8px}</style><h2>Blackbox Wi-Fi</h2>Enter your 2.4 GHz network exactly, including spaces.<form method=post>Network<br><input name=s required maxlength=32><br>Password<br><input type=password name=p maxlength=63><br><button>Connect</button></form><a href='/'>View local dashboard</a>");
  });
  web.on("/setup",HTTP_POST,[](){
    if(!ap || web.client().localIP()!=WiFi.softAPIP()){web.send(403);return;}
    String s=web.arg("s"),p=web.arg("p");
    if(!s.length() || s.length()>32 || p.length()>63){web.send(400);return;}
    prefs.putString("ssid",s);prefs.putString("pass",p);
    web.send(200,"text/plain","Reconnecting. Join your home Wi-Fi and open http://blackbox.local/ or check Serial Monitor for the IP.");
    delay(900);ESP.restart();
  });
  const char* fields[]={"X-Blackbox"};web.collectHeaders(fields,1);web.begin();
  delay(2200);
  if(USE_MIC) attachInterrupt(digitalPinToInterrupt(MIC_PIN),heard,ACTIVE==LOW?FALLING:RISING);
}
void loop(){
  serviceDial();
  uint32_t now=millis();
  bool connected=WiFi.status()==WL_CONNECTED;
  if(!connected && !ap && (!ssid.length() || now>30000)){
    ap=WiFi.softAP("BLACKBOX-Setup",apKey.c_str());
    if(ap) Serial.printf("BLACKBOX-Setup key %s http://192.168.4.1/setup\n",apKey.c_str());
  }
  if(connected && !online){
    if(ap){WiFi.softAPdisconnect(true);ap=false;}
    MDNS.begin("blackbox");
    Serial.print("Open http://"); Serial.println(WiFi.localIP());
  }
  online=connected;
  if(!online && ssid.length() && now-retryAt>=30000){
    retryAt=now; Serial.println("Retrying Wi-Fi"); WiFi.reconnect();
  }
  if(firstRead || now-readAt>=5000){
    firstRead=false; readAt=now;
    rh=dht.readHumidity(); tempC=dht.readTemperature();
    Serial.printf("C %.1f RH %.1f DO %d\n",tempC,rh,digitalRead(MIC_PIN));
  }
  bool valid=time(nullptr)>1700000000;
  if(firstLog || now-logAt>=300000 || (valid && !synced)){
    firstLog=false; synced=valid; logAt=now; recordRow("sample");baseline(true);
  }
  climateCheck(millis());updateFocus(millis());listenRoom(millis());
  if(online || ap) web.handleClient();
  delay(2);
}


