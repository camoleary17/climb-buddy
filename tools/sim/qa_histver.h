#pragma once

// Included from qa_cases.h, inside namespace sim.
inline void histVerRequire(bool ok, const char *what) {
  if (ok) {
    return;
  }
  fprintf(stderr, "history version: %s\n", what);
  exit(1);
}

inline void addHistVerCases(std::vector<Scenario> &cases) {
  const Seed kip = {1, 50, true};
  cases.push_back({"a-wider-record-still-shows-the-graded-send-after-reboot", kip, {
    wait(200), tap("send.only"), wait(250), tapLabel("V4"), wait(400), reboot(), wait(400),
    tap("log"), wait(200), slide("log.pan-from", "log.pan-to"), wait(200), tap("log.history"), wait(300),
    expectText("NOW"), expectText("V4"), expectText("1S"), expectNvs("happy", 60),
  }});

  // A version 1 log: two 8-byte sessions, then their climbs. Mark is not stored.
  uint8_t v1[kHistBytes] = {};
  v1[0] = kHistVersion1;
  v1[1] = 1;
  v1[2] = 5;
  v1[3] = 10;
  v1[4] = 2;
  v1[5] = 1;
  v1[6] = 200;
  v1[7] = 0;
  v1[8] = 1;
  v1[9] = 2;
  v1[10] = 1;
  v1[11] = 2;
  v1[12] = 5;
  v1[13] = kGradeUnset;
  v1[14] = 3;
  v1[15] = (uint8_t)(0x80 | 5);
  v1[16] = 201;
  v1[17] = 0;
  v1[18] = 0;
  v1[19] = 4;
  v1[20] = 2;
  v1[21] = 2;
  v1[22] = kGradeUnset;
  v1[23] = 10;
  v1[24] = (uint8_t)(0x80 | 0x40 | 10);
  v1[25] = (uint8_t)kGradeSkip;

  History oldLog;
  historyUnpack(oldLog, v1);
  histVerRequire(oldLog.count == 2 && oldLog.open == 1 && oldLog.rope == 1, "version 1 header");
  histVerRequire(oldLog.lastBoulder == 5 && oldLog.lastRope == 10, "version 1 grades");
  histVerRequire(oldLog.climbCount == 4, "version 1 climb count");
  histVerRequire(oldLog.sessions[0].start == 200 && oldLog.sessions[0].extra == 1, "version 1 first day");
  histVerRequire(oldLog.sessions[0].attempts == 2 && oldLog.sessions[0].sends == 1 && oldLog.sessions[0].kept == 2, "version 1 first counts");
  histVerRequire(oldLog.sessions[0].hardBoulder == 5 && oldLog.sessions[0].hardRope == kGradeUnset, "version 1 first grades");
  histVerRequire(oldLog.sessions[0].mark == 0 && oldLog.sessions[0].from == 0, "version 1 first mark");
  histVerRequire(oldLog.climbs[0] == 3 && oldLog.climbs[1] == (uint8_t)(0x80 | 5), "version 1 first climbs");
  histVerRequire(oldLog.sessions[1].start == 201 && oldLog.sessions[1].extra == 0, "version 1 second day");
  histVerRequire(oldLog.sessions[1].attempts == 4 && oldLog.sessions[1].sends == 2 && oldLog.sessions[1].kept == 2, "version 1 second counts");
  histVerRequire(oldLog.sessions[1].hardBoulder == kGradeUnset && oldLog.sessions[1].hardRope == 10, "version 1 second grades");
  histVerRequire(oldLog.sessions[1].mark == 0 && oldLog.sessions[1].from == 2, "version 1 second mark");
  histVerRequire(oldLog.climbs[2] == (uint8_t)(0x80 | 0x40 | 10) && oldLog.climbs[3] == (uint8_t)kGradeSkip, "version 1 second climbs");
  histVerRequire(historyUsed(oldLog) == 6 + 10 * 2 + 4, "version 1 used size");

  uint8_t packed[kHistBytes];
  historyPack(oldLog, packed);
  histVerRequire(packed[0] == kHistVersion, "pack writes version 2");
  histVerRequire(packed[14] == 0 && packed[15] == 0, "packed version 1 mark is 0");
  histVerRequire(packed[16] == 3 && packed[17] == (uint8_t)(0x80 | 5), "climbs follow the 10-byte record");
  histVerRequire(packed[18] == 201 && packed[26] == 0 && packed[27] == 0, "second session is 10 bytes");
  History repacked;
  historyUnpack(repacked, packed);
  histVerRequire(historySame(oldLog, repacked), "version 1 survives a version 2 round trip");
  histVerRequire(repacked.sessions[0].mark == 0 && repacked.sessions[1].mark == 0, "version 1 mark stays 0");
  histVerRequire(repacked.sessions[0].hardBoulder == 5 && repacked.sessions[1].hardRope == 10, "version 1 grades stay");
  histVerRequire(repacked.sessions[0].attempts == 2 && repacked.sessions[1].sends == 2, "version 1 counts stay");

  // Version 2 stores the mark after hardRope. Bits 11-13 in the buffer are dropped.
  const uint16_t midnight = kHistMinuteValid;
  const uint16_t outdoorEnd = (uint16_t)(kHistOutdoor | kHistMinuteValid | 1439);
  const uint16_t outdoorOnly = kHistOutdoor;
  uint8_t v2[kHistBytes] = {};
  v2[0] = kHistVersion;
  v2[1] = 0;
  v2[2] = 9;
  v2[3] = 6;
  v2[4] = 3;
  v2[5] = 2;
  v2[6] = 40;
  v2[7] = 0;
  v2[8] = 0;
  v2[9] = 0;
  v2[10] = 1;
  v2[11] = 1;
  v2[12] = 9;
  v2[13] = kGradeUnset;
  v2[14] = (uint8_t)(midnight | (7u << 11));
  v2[15] = (uint8_t)((midnight | (7u << 11)) >> 8);
  v2[16] = (uint8_t)(0x80 | 9);
  v2[17] = 41;
  v2[18] = 0;
  v2[19] = 0;
  v2[20] = 3;
  v2[21] = 0;
  v2[22] = 1;
  v2[23] = kGradeUnset;
  v2[24] = 6;
  v2[25] = (uint8_t)outdoorEnd;
  v2[26] = (uint8_t)(outdoorEnd >> 8);
  v2[27] = (uint8_t)(0x40 | 6);
  v2[28] = 42;
  v2[29] = 0;
  v2[30] = 4;
  v2[31] = 1;
  v2[32] = 2;
  v2[33] = 1;
  v2[34] = 3;
  v2[35] = kGradeUnset;
  v2[36] = (uint8_t)outdoorOnly;
  v2[37] = (uint8_t)(outdoorOnly >> 8);
  v2[38] = (uint8_t)(0x80 | 3);

  History fresh;
  historyUnpack(fresh, v2);
  histVerRequire(fresh.count == 3 && fresh.open == 2 && fresh.climbCount == 3, "version 2 header");
  histVerRequire(fresh.lastBoulder == 9 && fresh.lastRope == 6, "version 2 grades");
  histVerRequire(fresh.sessions[0].sends == 1 && fresh.sessions[0].attempts == 0 && fresh.sessions[0].kept == 1, "version 2 midnight counts");
  histVerRequire(fresh.sessions[0].hardBoulder == 9 && fresh.sessions[0].mark == midnight, "version 2 midnight mark");
  histVerRequire((fresh.sessions[0].mark & (7u << 11)) == 0, "version 2 drops bits 11-13");
  histVerRequire(fresh.climbs[0] == (uint8_t)(0x80 | 9) && fresh.sessions[0].from == 0, "version 2 midnight climb");
  histVerRequire(fresh.sessions[1].attempts == 3 && fresh.sessions[1].sends == 0 && fresh.sessions[1].kept == 1, "version 2 outdoor counts");
  histVerRequire(fresh.sessions[1].hardRope == 6 && fresh.sessions[1].mark == outdoorEnd, "version 2 outdoor minute");
  histVerRequire(fresh.climbs[1] == (uint8_t)(0x40 | 6) && fresh.sessions[1].from == 1, "version 2 outdoor climb");
  histVerRequire(fresh.sessions[2].attempts == 1 && fresh.sessions[2].sends == 2 && fresh.sessions[2].kept == 1, "version 2 third counts");
  histVerRequire(fresh.sessions[2].hardBoulder == 3 && fresh.sessions[2].mark == outdoorOnly, "version 2 outdoor bit");
  histVerRequire(fresh.climbs[2] == (uint8_t)(0x80 | 3), "version 2 third climb");
  histVerRequire(historyUsed(fresh) == 6 + 10 * 3 + 3, "version 2 used size");

  fresh.sessions[0].mark = (uint16_t)(midnight | (7u << 11));
  fresh.sessions[1].mark = (uint16_t)(outdoorEnd | (7u << 11));
  fresh.sessions[2].mark = (uint16_t)(outdoorOnly | (7u << 11));
  uint8_t again[kHistBytes];
  historyPack(fresh, again);
  histVerRequire(again[0] == kHistVersion, "round trip writes version 2");
  histVerRequire(again[14] == (uint8_t)midnight && again[15] == (uint8_t)(midnight >> 8), "packed midnight drops bits 11-13");
  histVerRequire(again[25] == (uint8_t)outdoorEnd && again[26] == (uint8_t)(outdoorEnd >> 8), "packed outdoor minute");
  histVerRequire(again[36] == (uint8_t)outdoorOnly && again[37] == (uint8_t)(outdoorOnly >> 8), "packed outdoor bit");
  History back;
  historyUnpack(back, again);
  histVerRequire(back.sessions[0].mark == midnight, "round trip keeps midnight");
  histVerRequire(back.sessions[1].mark == outdoorEnd, "round trip keeps the outdoor minute");
  histVerRequire(back.sessions[2].mark == outdoorOnly, "round trip keeps the outdoor bit");
  histVerRequire(back.sessions[0].sends == 1 && back.sessions[1].attempts == 3 && back.sessions[2].sends == 2, "round trip keeps counts");
  histVerRequire(back.sessions[0].hardBoulder == 9 && back.sessions[1].hardRope == 6 && back.sessions[2].hardBoulder == 3, "round trip keeps grades");
  histVerRequire(back.climbs[0] == (uint8_t)(0x80 | 9) && back.climbs[1] == (uint8_t)(0x40 | 6), "round trip keeps climbs");
  histVerRequire(historySame(back, fresh), "round trip matches");

  History added;
  historyClear(added);
  historyAdd(added, true, false, 5, 0);
  int bornMinute = clockHour * 60 + clockMinute;
  if (bornMinute < 0) {
    bornMinute = 0;
  }
  if (bornMinute > 1439) {
    bornMinute = 1439;
  }
  histVerRequire(added.count == 1 && added.sessions[0].mark == (uint16_t)(kHistMinuteValid + bornMinute), "historyAdd stores the start minute");
  histVerRequire(added.sessions[0].sends == 1 && added.sessions[0].hardBoulder == 5, "historyAdd stores the grade");
  histVerRequire(added.climbs[added.sessions[0].from] == packClimb(true, false, 5), "historyAdd stores the climb");

  History junk;
  junk.count = 4;
  junk.climbCount = 8;
  junk.open = 1;
  junk.rope = 1;
  junk.lastBoulder = 4;
  junk.lastRope = 8;
  junk.sessions[0].mark = outdoorEnd;
  junk.sessions[0].sends = 6;
  junk.sessions[0].hardBoulder = 2;
  junk.climbs[0] = 0x89;
  uint8_t bad[kHistBytes];
  memset(bad, 0x5A, sizeof(bad));
  bad[0] = 99;
  bad[4] = 3;
  Pet keptPet = pet;
  pet.happiness = 64;
  pet.progress.gained = 17;
  pet.stats.totalSends = 5;
  historyUnpack(junk, bad);
  bool petKept = pet.happiness == 64 && pet.progress.gained == 17 && pet.stats.totalSends == 5;
  pet = keptPet;
  histVerRequire(petKept, "version 99 left the pet");
  histVerRequire(junk.count == 0 && junk.climbCount == 0 && junk.open == kNoSession && junk.rope == 0, "version 99 cleared the history");
  histVerRequire(junk.lastBoulder == kGradeUnset && junk.lastRope == kGradeUnset, "version 99 cleared the grades");
  histVerRequire(junk.sessions[0].mark == 0 && junk.sessions[0].sends == 0, "version 99 cleared the session");
  histVerRequire(junk.sessions[0].hardBoulder == kGradeUnset && junk.sessions[3].hardRope == kGradeUnset, "version 99 cleared hard grades");
  histVerRequire(junk.climbs[0] == 0, "version 99 cleared the climbs");
}
