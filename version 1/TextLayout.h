#pragma once
// =====================================================================
//  TextLayout.h  -  word-wraps the text typed on the web page so it fits the OLED.
//  The web page (webpage.h) uses the very same rules, so its preview matches the screen.
// =====================================================================
#include <Arduino.h>
#include <string.h>

struct TextLayout { char line[8][24]; int count; };   // count may exceed rows = text too long

static inline void layoutText(const char* s, int cols, int rows, TextLayout& L) {
  L.count = 0;
  char cur[24];
  int curLen = 0;
  auto pushLine = [&](const char* txt, int n) {
    if (L.count < rows) { memcpy(L.line[L.count], txt, n); L.line[L.count][n] = 0; }
    L.count++;
  };
  const char* p = s;
  while (true) {
    const char* q = p;
    while (*q && *q != '\n') q++;                         // one paragraph = p..q
    curLen = 0;
    const char* w = p;
    while (w < q) {
      while (w < q && *w == ' ') w++;
      if (w >= q) break;
      const char* we = w;
      while (we < q && *we != ' ') we++;
      int wl = (int)(we - w);
      while (wl > cols) {                                 // word longer than a line: split it
        if (curLen) { pushLine(cur, curLen); curLen = 0; }
        pushLine(w, cols);
        w += cols; wl -= cols;
      }
      if (curLen == 0) { memcpy(cur, w, wl); curLen = wl; }
      else if (curLen + 1 + wl <= cols) { cur[curLen++] = ' '; memcpy(cur + curLen, w, wl); curLen += wl; }
      else { pushLine(cur, curLen); memcpy(cur, w, wl); curLen = wl; }
      w = we;
    }
    pushLine(cur, curLen);                                // end of paragraph (may be empty)
    if (!*q) break;
    p = q + 1;
  }
}
