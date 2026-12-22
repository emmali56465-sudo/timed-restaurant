#include "view/AppDelegate.h"
#include "cocos2d.h"

USING_NS_CC;

void InstallMacAsciiInputGuard();

int main(int argc, char* argv[]) {
  InstallMacAsciiInputGuard();
  AppDelegate app;
  return Application::getInstance()->run();
}
