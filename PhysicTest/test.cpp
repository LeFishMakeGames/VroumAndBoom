
#include <gtest/gtest.h>
#include "../VroumAndBoomLib/physic/collision/CollisionEvent.h"

namespace {
const EntityId A(1, 1), B(2, 1), C(3, 1);

ContactSnapshot snap(EntityId a, EntityId b, double speed,
                     Vec3 p = Vec3(0, 0, 0), Vec3 n = Vec3(1, 0, 0)) {
    ContactSnapshot s; s.idA = a; s.idB = b; s.point = p; s.normal = n; s.closingSpeed = speed;
    return s;
}

struct Recorder : ICollisionListener {
    std::vector<CollisionEvent> got;
    void onCollision(const CollisionEvent& e) override { got.push_back(e); }
};

struct Sim {
    CollisionEventGenerator gen;
    std::vector<CollisionEvent> all;
    std::vector<CollisionEvent> step(std::uint64_t i, std::vector<ContactSnapshot> s,
                                     Coverage c = Coverage::Complete) {
        std::vector<CollisionEvent> out;
        gen.generate(s, c, i, out);
        all.insert(all.end(), out.begin(), out.end());
        return out;
    }
    int count(CollisionEventType t) const {
        int n = 0; for (auto& e : all) if (e.type == t) ++n; return n;
    }
};
const CollisionEventType ENTER = CollisionEventType::Enter, EXIT = CollisionEventType::Exit;
}

TEST(CollisionEvent, EV01_ContactProducesEnter) {
    Sim s; Recorder r; CollisionEventDispatcher d; d.subscribe(&r);
    d.publish(s.step(12, {snap(A, B, 4.0, Vec3(1, 1, 0), Vec3(-1, 0, 0))}));
    ASSERT_EQ(r.got.size(), 1u);
    const CollisionEvent& e = r.got[0];
    EXPECT_EQ(e.type, ENTER);
    EXPECT_NEAR(e.impactSpeed, 4.0, 0.001);
    EXPECT_EQ(e.idA, A); EXPECT_EQ(e.idB, B);
    EXPECT_DOUBLE_EQ(e.point.x, 1); EXPECT_DOUBLE_EQ(e.normal.x, -1);
    EXPECT_EQ(e.stepIndex, 12u);
}

TEST(CollisionEvent, EV02_NoContactProducesNoEvent) {
    Sim s;
    for (int i = 1; i <= 10; ++i) s.step(i, {});
    EXPECT_TRUE(s.all.empty());
    EXPECT_EQ(s.gen.activePairCount(), 0u);
}

TEST(CollisionEvent, EV03_FourContactsGiveOnePair) {
    Sim s;
    EntityId g = EntityId::worldGround();
    auto out = s.step(8, {snap(A, g, 1, Vec3(0, 1, 0)), snap(A, g, 2, Vec3(1, 1, 0)),
                          snap(A, g, 4, Vec3(2, 1, 0)), snap(A, g, 3, Vec3(3, 1, 0))});
    ASSERT_EQ(out.size(), 1u);
    EXPECT_DOUBLE_EQ(out[0].impactSpeed, 4);
    EXPECT_DOUBLE_EQ(out[0].point.x, 2);
}

TEST(CollisionEvent, EV04_EnterThenExitOnly) {
    Sim s;
    s.step(1, {snap(A, B, 4.0)});
    for (int i = 2; i <= 4; ++i) s.step(i, {snap(A, B, 0.05)});
    s.step(5, {}); s.step(6, {});
    ASSERT_EQ(s.all.size(), 2u);
    EXPECT_EQ(s.all[0].type, ENTER); EXPECT_EQ(s.all[0].stepIndex, 1u);
    EXPECT_EQ(s.all[1].type, EXIT);  EXPECT_EQ(s.all[1].stepIndex, 4u);
}

TEST(CollisionEvent, EV05_PairOrderingIsStable) {
    Sim s;
    auto o1 = s.step(1, {snap(A, B, 4, Vec3(0, 0, 0), Vec3(-1, 0, 0))});
    auto o2 = s.step(2, {snap(B, A, 4, Vec3(0, 0, 0), Vec3(1, 0, 0))});
    EXPECT_EQ(o1.size(), 1u);
    EXPECT_EQ(o2.size(), 0u);
    EXPECT_EQ(o1[0].idA, A);
}

TEST(CollisionEvent, EV06_GroundHasNoBodyPointer) {
    Sim s;
    auto out = s.step(1, {snap(EntityId(4, 2), EntityId::worldGround(), 3)});
    ASSERT_EQ(out.size(), 1u);
    EXPECT_EQ(out[0].type, ENTER);
    EXPECT_TRUE(out[0].idB.isWorldGround());
    EXPECT_DOUBLE_EQ(out[0].impactSpeed, 3);
}

TEST(CollisionEvent, EV07_ResetInvalidatesPreviousPairs) {
    Sim s;
    s.step(1, {snap(A, B, 4)});
    s.gen.reset();
    s.step(1, {snap(EntityId(1, 2), EntityId(2, 2), 4)});
    EXPECT_EQ(s.count(ENTER), 2);
    EXPECT_EQ(s.count(EXIT), 0);
}

TEST(CollisionEvent, EV09_DispatcherNotifiesSubscribers) {
    Recorder r1, r2; CollisionEventDispatcher d;
    d.subscribe(&r1); auto t2 = d.subscribe(&r2);
    CollisionEvent e;
    e.type = ENTER; d.publish({e});
    EXPECT_EQ(r1.got.size(), 1u); EXPECT_EQ(r2.got.size(), 1u);
    d.unsubscribe(t2);
    e.type = EXIT; d.publish({e});
    EXPECT_EQ(r1.got.size(), 2u); EXPECT_EQ(r2.got.size(), 1u);
}

TEST(CollisionEvent, Dispatcher_UnsubscribeDuringPublishIsSafe) {
    struct Self : ICollisionListener {
        CollisionEventDispatcher* d = nullptr; CollisionEventDispatcher::Token t = 0; int calls = 0;
        void onCollision(const CollisionEvent&) override { ++calls; d->unsubscribe(t); }
    } self;
    Recorder other; CollisionEventDispatcher d;
    self.d = &d; self.t = d.subscribe(&self); d.subscribe(&other);
    CollisionEvent e; d.publish({e, e});
    EXPECT_EQ(self.calls, 1);
    EXPECT_EQ(other.got.size(), 2u);
    EXPECT_EQ(d.listenerCount(), 1u);
}

TEST(CollisionEvent, EV13_RestingStackIsSilent) {
    Sim s;
    EntityId g = EntityId::worldGround();
    for (int i = 1; i <= 600; ++i)
        s.step(i, {snap(A, B, 0.05), snap(A, C, 0.05), snap(B, C, 0.05), snap(A, g, 0.05)});
    EXPECT_TRUE(s.all.empty());
}

TEST(CollisionEvent, EV14_SubthresholdContactNeverExits) {
    Sim s;
    for (int i = 1; i <= 3; ++i) s.step(i, {snap(A, B, 0.99)});
    s.step(4, {}); s.step(5, {});
    EXPECT_TRUE(s.all.empty());
}

TEST(CollisionEvent, EV15_ReimpactWhileStillTouching) {
    Sim s;
    s.step(1, {snap(A, B, 4)});
    for (int i = 2; i <= 5; ++i) s.step(i, {snap(A, B, 0.05)});
    s.step(6, {snap(A, B, 5)});
    s.step(7, {}); s.step(8, {});
    ASSERT_EQ(s.all.size(), 4u);
    EXPECT_EQ(s.all[0].type, ENTER); EXPECT_EQ(s.all[0].stepIndex, 1u);
    EXPECT_EQ(s.all[1].type, EXIT);  EXPECT_EQ(s.all[1].stepIndex, 4u);
    EXPECT_EQ(s.all[2].type, ENTER); EXPECT_EQ(s.all[2].stepIndex, 6u);
    EXPECT_EQ(s.all[3].type, EXIT);  EXPECT_EQ(s.all[3].stepIndex, 8u);
}

TEST(CollisionEvent, EV16_OneMissingStepDoesNotExit) {
    Sim s;
    s.step(1, {snap(A, B, 4)});
    s.step(2, {}); s.step(3, {snap(A, B, 0.05)});
    s.step(4, {}); s.step(5, {});
    ASSERT_EQ(s.all.size(), 2u);
    EXPECT_EQ(s.all[0].stepIndex, 1u);
    EXPECT_EQ(s.all[1].type, EXIT); EXPECT_EQ(s.all[1].stepIndex, 5u);
}

TEST(CollisionEvent, EV17_IndependentPairs) {
    Sim s;
    auto out = s.step(1, {snap(A, B, 4), snap(B, EntityId::worldGround(), 0.1), snap(A, C, 2)});
    EXPECT_EQ(out.size(), 2u);
    for (auto& e : out) EXPECT_EQ(e.type, ENTER);
}

TEST(CollisionEvent, EV19_IncompleteStepDoesNotCauseFalseExit) {
    Sim s;
    s.step(1, {snap(A, B, 4)});
    s.step(2, {}, Coverage::Incomplete);
    s.step(3, {}, Coverage::Incomplete);
    s.step(4, {snap(A, B, 0.05)});
    EXPECT_EQ(s.count(ENTER), 1);
    EXPECT_EQ(s.count(EXIT), 0);
}

TEST(CollisionEvent, PurgeEntityRemovesPairHistoryWithoutExit) {
    Sim s;
    s.step(1, {snap(A, B, 4), snap(B, C, 4)});
    s.gen.purgeEntity(B);
    EXPECT_EQ(s.gen.activePairCount(), 0u);
    s.step(2, {}); s.step(3, {});
    EXPECT_EQ(s.count(EXIT), 0);
}