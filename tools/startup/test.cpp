// Host test of the actual firmware player. Run from the repository root.
// g++ -std=c++17 tools/startup/test.cpp -o build/startup-test
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

constexpr int kCharacterCount = 4, kCallVolume = 144;
static uint32_t now, transfer;
uint32_t millis() { return now; }
void delay(uint32_t n) { now += n; }
struct TestDisplay {
  int x, y, w, h;
  uint16_t panel[240][320];
  void setClipRect(int a, int b, int width, int height) {
    assert(a >= 0 && b >= 0 && a+width <= 320 && b+height <= 240);
    x=a; y=b; w=width; h=height;
  }
  void clearClipRect() { w=h=0; }
};
struct TestSpeaker {
  bool available, running;
  int calls, starts;
  uint8_t volume;
  const int16_t *samples;
  unsigned length;
  uint8_t getVolume() { return volume; }
  void setVolume(uint8_t v) { volume=v; }
  bool begin() { ++starts; return running=available; }
  void end() { running=false; }
  void playRaw(const int16_t *data, unsigned n, unsigned rate, bool stereo, int repeats, int ch, bool) {
    assert(running && rate==24000 && !stereo && repeats==1 && ch==0 && volume==kCallVolume);
    samples=data; length=n; ++calls;
  }
};
static FILE *video;
struct {
  TestDisplay Display;
  TestSpeaker Speaker;
  void update() {
    if (video) assert(fwrite(Display.panel,1,sizeof(Display.panel),video)==sizeof(Display.panel));
  }
} M5;
struct M5Canvas {
  uint16_t buffer[240][320];
  void *getBuffer() { return buffer; }
  void pushSprite(int x, int y) {
    assert(!x && !y);
    auto &d=M5.Display;
    for(int row=d.y;row<d.y+d.h;row++)
      memcpy(d.panel[row]+d.x,buffer[row]+d.x,2*d.w);
    assert(memcmp(buffer,d.panel,sizeof(buffer))==0);
    delay(transfer);
  }
};
#include "../../climb-buddy/startup.h"

int main(int argc,char **argv) {
  static M5Canvas canvas;
  static uint16_t last[240][320];
  const unsigned counts[]={66,69,72,69,78};
  for(int i=0;i<=kCharacterCount;i++){
    int saved=i==kCharacterCount?-1:i;
    const auto &clip=startup::selectClip(saved);
    assert(&clip==&startup::clips[i] && clip.frames==counts[i]);
    for(int pass=0;pass<3;pass++){
      // Include a millis rollover, a muted boot, slow SPI and a failed audio init.
      now=UINT32_MAX-750;
      const auto start=now;
      transfer=pass==1?58:6;
      M5.Speaker={}; M5.Speaker.volume=82; M5.Speaker.available=pass!=2;
      memset(canvas.buffer,0x55,sizeof(canvas.buffer));
      memset(M5.Display.panel,0xaa,sizeof(M5.Display.panel));
      std::string prefix;
      if(argc==2 && pass==0){
        prefix=std::string(argv[1])+"/"+std::to_string(i);
        video=fopen((prefix+".rgb565be").c_str(),"wb");
        assert(video);
      }
      startup::play(canvas,saved,pass!=1);
      const auto &s=M5.Speaker;
      assert(s.volume==82 && !s.running && !M5.Display.w);
      assert(s.calls==(pass==0) && s.starts==(pass!=1));
      assert(now-start>=clip.frames*1000/30 && now-start<=clip.frames*1000/30+transfer);
      if(!pass){
        assert(s.samples==clip.sound && s.length==clip.frames*800u);
        memcpy(last,M5.Display.panel,sizeof(last));
        if(video){
          fclose(video);video=nullptr;
          FILE *audio=fopen((prefix+".pcm").c_str(),"wb");
          assert(audio && fwrite(s.samples,2,s.length,audio)==s.length);
          fclose(audio);
        }
      }else assert(memcmp(last,M5.Display.panel,sizeof(last))==0);
    }
  }
  assert(&startup::selectClip(4)==&startup::selectClip(-1));
  assert(&startup::selectClip(999)==&startup::selectClip(-1));
  puts("All five startup paths passed.");
}
