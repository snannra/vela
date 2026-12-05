#include "BleProtocol.h"
#include <string.h>
#ifdef VELA_STANDALONE_TESTS
#include <assert.h>
#define CHECK(x) assert(x)
#define RUN_TEST(x) x()
#define UNITY_BEGIN() ((void)0)
#define UNITY_END() 0
#else
#include <unity.h>
#define CHECK(x) TEST_ASSERT_TRUE(x)
#endif
using namespace vela_ble;
void setUp() {}
void tearDown() {}
class MockTransport : public Transport {
public:
    Kind kind = Kind::Device;
    uint8_t frame[28]{};
    size_t length = 0;
    bool publish(Kind k, const uint8_t* p, size_t n) override {
        if (!p || n > sizeof(frame)) return false;
        kind = k; length = n; memcpy(frame,p,n); return true;
    }
};
void test_device_and_daily_little_endian() {
    uint8_t b[32]{}; Device d{1,2,3,0x12345678};
    const uint8_t expected[]{1,1,1,0,2,0,3,0,0x78,0x56,0x34,0x12};
    CHECK(encodeDevice(b,sizeof b,d) == sizeof expected); CHECK(memcmp(b,expected,sizeof expected)==0);
    CHECK(encodeDaily(b,sizeof b,0x12345678) == 6);
    const uint8_t daily[]{1,3,0x78,0x56,0x34,0x12}; CHECK(memcmp(b,daily,sizeof daily)==0);
}
void test_unavailable_and_invalid_values() {
    uint8_t b[32]{};
    CHECK(encodeBattery(b,sizeof b,255)==3 && b[2]==255);
    CHECK(encodeBattery(b,sizeof b,101)==0);
    CHECK(encodeHeart(b,sizeof b,UNKNOWN_U16)==4 && b[2]==255 && b[3]==255);
    CHECK(encodeHeart(b,sizeof b,0)==0); CHECK(encodeHeart(b,sizeof b,241)==0);
    CHECK(encodeHeart(b,sizeof b,75)==4 && b[2]==75);
}
void test_config_decode_and_validation() {
    uint8_t b[8]{}; Config a{750,1000}, c{500,600};
    CHECK(encodeConfig(b,sizeof b,a)==6); CHECK(decodeConfig(b,6,c));
    CHECK(c.walkingStepMm==750 && c.runningStepMm==1000);
    b[0]=2; CHECK(!decodeConfig(b,6,c)); CHECK(c.walkingStepMm==750);
    b[0]=1; CHECK(!decodeConfig(b,5,c)); CHECK(!decodeConfig(b,7,c));
    b[2]=0; b[3]=0; CHECK(!decodeConfig(b,6,c)); CHECK(c.walkingStepMm==750);
    CHECK(encodeConfig(b,sizeof b,Config{99,1000})==0);
}
void test_workout_and_transport() {
    Workout w{0x12345678,Activity::Walking,WorkoutState::Active,60000,50000,100,7500,120,UNKNOWN_U16};
    uint8_t b[28]{}; CHECK(encodeWorkout(b,sizeof b,w,false)==28);
    const uint8_t expected[]{1,5,0x78,0x56,0x34,0x12,1,1,0x60,0xea,0,0,0x50,0xc3,0,0,100,0,0,0,0x4c,0x1d,0,0,120,0,255,255};
    CHECK(memcmp(b,expected,sizeof expected)==0);
    MockTransport mock; Transport& transport=mock; CHECK(transport.publish(Kind::Workout,b,sizeof b));
    CHECK(mock.kind==Kind::Workout && mock.length==sizeof b && memcmp(mock.frame,b,sizeof b)==0);
    CHECK(!encodeWorkout(b,sizeof b,w,true)); w.state=WorkoutState::Finished;
    CHECK(encodeWorkout(b,sizeof b,w,true)==28 && b[1]==6);
    w.activeMs=60001; CHECK(encodeWorkout(b,sizeof b,w,true)==0);
}
void test_output_unchanged_on_failure() {
    uint8_t b[28]; memset(b,0xa5,sizeof b);
    Workout w{1,Activity::Running,WorkoutState::Active,100,50,2,200,120,60};
    CHECK(!encodeWorkout(b,27,w,false));
    for (uint8_t x:b) CHECK(x==0xa5);
    CHECK(!encodeWorkout(nullptr,sizeof b,w,false));
    w.id=0; CHECK(!encodeWorkout(b,sizeof b,w,false));
    for (uint8_t x:b) CHECK(x==0xa5);
}
int main() {
    UNITY_BEGIN(); RUN_TEST(test_device_and_daily_little_endian); RUN_TEST(test_unavailable_and_invalid_values);
    RUN_TEST(test_config_decode_and_validation); RUN_TEST(test_workout_and_transport); RUN_TEST(test_output_unchanged_on_failure);
    return UNITY_END();
}
