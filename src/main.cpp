#include <Arduino.h>
#include <SPI.h>
#include <ELECHOUSE_CC1101_SRC_DRV.h>
#include <RCSwitch.h>
#include "artika.h"

constexpr int PIN_SCK=18, PIN_MISO=19, PIN_MOSI=23, PIN_CS=5;
constexpr int PIN_DATA=4, PIN_GDO2=16;
constexpr float RF_MHZ=433.92f;
constexpr unsigned REPEATS=6;
RCSwitch rf;
bool ready=false, candidate=false, learned=false, raw=false;
uint16_t candidateAddress=0, address=0;
unsigned candidatePulse=351, pulse=351;
uint32_t lastPacket=0, count=0;
unsigned lastBits=0, lastProtocol=0;
uint32_t lastPrint=0;
bool printed=false;
char line[96]; size_t used=0; bool overflow=false;

void help() {
    Serial.println("help | status | raw on | raw off | learn | forget | send <name> | commands");
    Serial.println("Press a button on your own remote, then type learn. TX requires explicit send.");
}
void commands() {
    for (const auto& c : Artika::commands) Serial.printf("%-10s 0x%02X\n", c.name, c.code);
    Serial.println("Community command map; verify on this fan. light/fan/reverse/beep are toggles.");
}
void startRx() {
    pinMode(PIN_DATA, INPUT);
    ELECHOUSE_cc1101.SetRx();
    delay(3);
    rf.resetAvailable();
    rf.enableReceive(digitalPinToInterrupt(PIN_DATA));
}
void status() {
    Serial.printf("radio=%s rx_count=%lu raw=%s\n",ready?"READY":"FAILED",(unsigned long)count,raw?"on":"off");
    if (candidate) Serial.printf("candidate=%04X pulse=%u us\n",candidateAddress,candidatePulse);
    if (learned) Serial.printf("learned=%04X pulse=%u us\n",address,pulse);
    else Serial.println("TX locked: no learned remote (RAM only)");
}
void receivePacket() {
    if (!ready || !rf.available()) return;
    // Freeze capture briefly so the library's raw timing buffer cannot be overwritten.
    rf.disableReceive();
    const uint32_t value=rf.getReceivedValue();
    const unsigned bits=rf.getReceivedBitlength();
    const unsigned protocol=rf.getReceivedProtocol();
    const unsigned delayUs=rf.getReceivedDelay();
    unsigned timings[49];
    const bool copyRaw=raw && bits==24;
    if (copyRaw) {
        const unsigned int* p=rf.getReceivedRawdata();
        for (unsigned i=0;i<49;i++) timings[i]=p[i];
    }
    rf.resetAvailable();
    rf.enableReceive(digitalPinToInterrupt(PIN_DATA));
    ++count;
    const bool matches=bits==24 && protocol==1 && delayUs>=250 && delayUs<=500;
    const auto* cmd=matches?Artika::byCode(value&0xff):nullptr;
    if (matches && cmd) {
        candidate=true; candidateAddress=(value>>8)&0xffff; candidatePulse=delayUs;
    }
    const uint32_t now=millis();
    if (printed && value==lastPacket && bits==lastBits && protocol==lastProtocol && now-lastPrint<250) return;
    printed=true; lastPacket=value; lastBits=bits; lastProtocol=protocol; lastPrint=now;
    Serial.printf("RX 0x%06lX bits=%u protocol=%u pulse=%u us",(unsigned long)value,bits,protocol,delayUs);
    if (matches) Serial.printf(" address=0x%04X cmd=0x%02X %s",(unsigned)((value>>8)&0xffff),(unsigned)(value&0xff),cmd?cmd->name:"unknown");
    Serial.println();
    if (copyRaw) {
        Serial.print("RAW us:");
        for (unsigned i=0;i<49;i++) Serial.printf(" %u",timings[i]);
        Serial.println();
    }
}
void send(const Artika::Command& cmd) {
    if (!ready || !learned) { Serial.println("ERR: radio not ready or remote not learned"); return; }
    const uint32_t value=Artika::packet(address,cmd.code);
    rf.disableReceive();
    ELECHOUSE_cc1101.setSidle();
    // In asynchronous TX the CC1101 uses GDO0 as an input. Switch radio first.
    ELECHOUSE_cc1101.SetTx();
    delay(2);
    rf.enableTransmit(PIN_DATA);
    digitalWrite(PIN_DATA,LOW);
    rf.setProtocol(1);
    rf.setPulseLength(pulse);
    rf.setRepeatTransmit(REPEATS);
    rf.send(value,24);
    digitalWrite(PIN_DATA,LOW);
    rf.disableTransmit();
    pinMode(PIN_DATA,INPUT);
    ELECHOUSE_cc1101.setSidle();
    startRx();
    Serial.printf("TX 0x%06lX %s pulse=%u repeats=%u; verify fan physically\n",(unsigned long)value,cmd.name,pulse,REPEATS);
}
void handle(char* s) {
    // Accept CR/LF and simple commands only; no arbitrary raw transmission.
    if (!strcmp(s,"help")) help();
    else if (!strcmp(s,"status")) status();
    else if (!strcmp(s,"commands")) commands();
    else if (!strcmp(s,"raw on")) {raw=true; Serial.println("RAW ON");}
    else if (!strcmp(s,"raw off")) {raw=false; Serial.println("RAW OFF");}
    else if (!strcmp(s,"learn")) {
        if (!ready || !candidate) {Serial.println("ERR: capture your remote first"); return;}
        address=candidateAddress; pulse=candidatePulse; learned=true;
        Serial.printf("Learned 0x%04X at %u us (RAM only). Confirm this matches your remote.\n",address,pulse);
    } else if (!strcmp(s,"forget")) {learned=false; candidate=false; Serial.println("TX locked");}
    else if (!strncmp(s,"send ",5)) {
        const auto* cmd=Artika::byName(s+5);
        if (cmd) send(*cmd); else Serial.println("ERR: unknown command; type commands");
    } else Serial.println("ERR: type help");
}
void setup() {
    Serial.begin(115200); delay(600);
    Serial.println("\nWAYNE RF GATEWAY v0.1.0 / BENCH / USB ONLY");
    pinMode(PIN_DATA,INPUT); pinMode(PIN_GDO2,INPUT);
    ELECHOUSE_cc1101.setSpiPin(PIN_SCK,PIN_MISO,PIN_MOSI,PIN_CS);
    ELECHOUSE_cc1101.setGDO0(PIN_DATA);
    // Probe SPI first with a bounded wait; legacy driver can block on missing hardware.
    pinMode(PIN_CS,OUTPUT); digitalWrite(PIN_CS,HIGH);
    SPI.begin(PIN_SCK,PIN_MISO,PIN_MOSI,PIN_CS);
    SPI.beginTransaction(SPISettings(1000000,MSBFIRST,SPI_MODE0));
    digitalWrite(PIN_CS,LOW);
    const uint32_t t=millis();
    while (digitalRead(PIN_MISO) && millis()-t<100) delay(1);
    const bool responsive=!digitalRead(PIN_MISO);
    uint8_t version=0xff;
    if (responsive) { SPI.transfer(0xF1); version=SPI.transfer(0); }
    digitalWrite(PIN_CS,HIGH); SPI.endTransaction();
    Serial.printf("CC1101 version register: 0x%02X\n",version);
    if (!responsive || version==0 || version==0xff) {
        Serial.println("SPI probe FAILED: check 3.3V, GND, CS, MISO, MOSI, SCK; reset after fixing."); help(); return;
    }
    ELECHOUSE_cc1101.Init();
    if (!ELECHOUSE_cc1101.getCC1101()) {Serial.println("CC1101 init FAILED"); help(); return;}
    ELECHOUSE_cc1101.setCCMode(0);
    ELECHOUSE_cc1101.setModulation(2);
    ELECHOUSE_cc1101.setMHZ(RF_MHZ);
    ELECHOUSE_cc1101.setRxBW(270.0);
    ELECHOUSE_cc1101.setDRate(5.0);
    ELECHOUSE_cc1101.setSyncMode(0);
    ELECHOUSE_cc1101.setPA(-10);
    rf.setReceiveTolerance(60);
    ready=true; startRx();
    Serial.println("CC1101 SPI OK | 433.92 MHz OOK | RX READY | TX locked");
    help();
}
void loop() {
    receivePacket();
    while (Serial.available()) {
        const char c=Serial.read();
        if (c=='\r' || c=='\n') {
            if (overflow) Serial.println("ERR: command too long");
            else if (used) {line[used]=0; handle(line);}
            used=0; overflow=false;
        } else if (!overflow) {
            if (used<sizeof(line)-1) line[used++]=c;
            else overflow=true;
        }
    }
    delay(1);
}
