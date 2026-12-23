#include <doctest/doctest.h>

#include <raknet/CCRakNetSlidingWindow.h>

namespace {
const uint32_t Mtu = 1464;

// What may be sent with nothing in flight, in datagrams
double window(RakNet::CCRakNetSlidingWindow& cc) {
    return cc.GetTransmissionBandwidth(0, 0, 0, true) / (double)Mtu;
}

// Sends datagrams and gets their ACKs while more data waits to be sent
void ack(RakNet::CCRakNetSlidingWindow& cc, int count) {
    for (int i = 0; i < count; i++) {
        const DatagramSequenceNumberType number = cc.GetAndIncrementNextDatagramSequenceNumber();
        cc.OnAck(0, 100000, false, 0, 0, Mtu, true, number);
    }
}

// Starts at one datagram and grows the window to `datagrams`
void open(RakNet::CCRakNetSlidingWindow& cc, int datagrams) {
    cc.Init(0, Mtu);
    ack(cc, datagrams - 1);
}
} // namespace

TEST_CASE("RakNet slow start adds a datagram per acknowledged one") {
    RakNet::CCRakNetSlidingWindow cc;
    open(cc, 1);
    CHECK(window(cc) == doctest::Approx(1));
    ack(cc, 10);
    CHECK(window(cc) == doctest::Approx(11));
}

TEST_CASE("RakNet slow start after a loss at a small window goes back to 32 datagrams") {
    RakNet::CCRakNetSlidingWindow cc;
    open(cc, 4);
    cc.OnNAK(0, 0);
    CHECK(window(cc) == doctest::Approx(1));
    ack(cc, 31);
    CHECK(window(cc) == doctest::Approx(32));
}

TEST_CASE("RakNet slow start after a loss at a big window goes back to half of it") {
    RakNet::CCRakNetSlidingWindow cc;
    open(cc, 100);
    cc.OnNAK(0, 0);
    CHECK(window(cc) == doctest::Approx(1));
    ack(cc, 49);
    CHECK(window(cc) == doctest::Approx(50));
    ack(cc, 1);
    CHECK(window(cc) == doctest::Approx(50).epsilon(0.01));
}
