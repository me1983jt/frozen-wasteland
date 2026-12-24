#ifndef DISPLAY_MONITOR_H
#define DISPLAY_MONITOR_H

namespace fallout {

int displayMonitorInit(int x, int availableWidth, int bottom);
int displayMonitorReset();
void displayMonitorExit();
void displayMonitorAddMessage(char* string);
void displayMonitorDisable();
void displayMonitorEnable();
void displayMonitorHide();
void displayMonitorShow();

} // namespace fallout

#endif /* DISPLAY_MONITOR_H */
