#import <Carbon/Carbon.h>
#import <Cocoa/Cocoa.h>

namespace {

void SelectAsciiInputSource() {
  TISInputSourceRef ascii_source =
      TISCopyCurrentASCIICapableKeyboardInputSource();
  if (ascii_source != nullptr) {
    TISSelectInputSource(ascii_source);
    CFRelease(ascii_source);
  }
}

}  // namespace

void InstallMacAsciiInputGuard() {
  SelectAsciiInputSource();
  [[NSNotificationCenter defaultCenter]
      addObserverForName:NSApplicationDidBecomeActiveNotification
                  object:nil
                   queue:[NSOperationQueue mainQueue]
              usingBlock:^(NSNotification* /*note*/) {
                SelectAsciiInputSource();
              }];
}
