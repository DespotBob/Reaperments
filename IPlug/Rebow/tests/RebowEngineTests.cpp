#include <iostream>

void TestNoteLength();
void TestSampleAccurateOutputAndPassThrough();
void TestVelocityShortensAttack();
void TestOutputParametersClass();
void TestBehaviorVelocityScaling();
void TestRetriggerModes();
void TestIndependentRetriggerModes();
void TestLegatoRetriggerModes();
void TestMuteAndSolo();
void TestDisplayReflectsPlayedCurves();

int main()
{
  TestNoteLength();
  TestSampleAccurateOutputAndPassThrough();
  TestVelocityShortensAttack();
  TestOutputParametersClass();
  TestBehaviorVelocityScaling();
  TestRetriggerModes();
  TestIndependentRetriggerModes();
  TestLegatoRetriggerModes();
  TestMuteAndSolo();
  TestDisplayReflectsPlayedCurves();
  std::cout << "All Rebow engine tests passed.\n";
  return 0;
}
