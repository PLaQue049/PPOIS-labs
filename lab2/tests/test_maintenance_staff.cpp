#include <catch2/catch_test_macros.hpp>

#include "Exceptions.h"
#include "Handover.h"
#include "Maintenance.h"
#include "Staff.h"
#include "TestSupport.h"

using namespace rental;
using support::day;

namespace {

ConditionReport report(int wear = 20, bool damaged = false) {
    return ConditionReport(1, support::today(), wear, "осмотр", damaged);
}

std::shared_ptr<RentalContract> contract() {
    return std::make_shared<RentalContract>(1, support::customer(), support::bicycle(), support::periodOf(day(2026, 11, 18), 5),
                                            Money::fromUnits(2500), Deposit(Money::fromUnits(1000)));
}

}  // namespace

TEST_CASE("ConditionReport: wear and repair", "[condition]") {
    const ConditionReport fine = report(20);
    CHECK_FALSE(fine.requiresRepair());
    CHECK(fine.wearIncreaseFrom(5) == 15);
    CHECK(fine.wearIncreaseFrom(50) == 0);
    CHECK(report(80).requiresRepair());
    CHECK(report(10, true).requiresRepair());
    CHECK(fine.summary() == "Предмет 1: износ 20%, повреждений нет");
    CHECK(report(10, true).summary() == "Предмет 1: износ 10%, есть повреждения");
    CHECK(fine.itemId() == 1);
    CHECK(fine.inspectedOn() == support::today());
    CHECK(fine.wearLevel() == 20);
    CHECK(fine.notes() == "осмотр");
    CHECK_FALSE(fine.isDamaged());
    CHECK_THROWS_AS(report(101), InvalidItemDataException);
    CHECK_THROWS_AS(report(-1), InvalidItemDataException);
}

TEST_CASE("MaintenanceTask: work stages", "[maintenance]") {
    MaintenanceTask task(1, 5, "Замена цепи", Money::fromUnits(300), day(2026, 11, 25));
    CHECK_THROWS_AS(task.complete(Money(1)), InvalidStateException);
    task.start();
    CHECK(task.status() == MaintenanceStatus::InProgress);
    CHECK_THROWS_AS(task.start(), InvalidStateException);
    task.complete(Money::fromUnits(350));
    CHECK(task.isDone());
    CHECK(task.cost() == Money::fromUnits(350));
    CHECK_THROWS_AS(task.postpone(1), InvalidStateException);
    CHECK(task.id() == 1);
    CHECK(task.itemId() == 5);
    CHECK(task.description() == "Замена цепи");
    CHECK(task.dueOn() == day(2026, 11, 25));
}

TEST_CASE("MaintenanceTask: overdue and postponement", "[maintenance]") {
    MaintenanceTask task(1, 5, "Замена цепи", Money(100), day(2026, 11, 25));
    CHECK_FALSE(task.isOverdueOn(day(2026, 11, 25)));
    CHECK(task.isOverdueOn(day(2026, 11, 26)));
    task.postpone(3);
    CHECK(task.dueOn() == day(2026, 11, 28));
    CHECK_THROWS_AS(MaintenanceTask(1, 1, "", Money(1), day(2026, 11, 25)), InvalidItemDataException);
    CHECK_THROWS_AS(MaintenanceTask(1, 1, "x", Money(-1), day(2026, 11, 25)), InvalidItemDataException);
}

TEST_CASE("MaintenanceLog: scheduling and reports", "[maintenance]") {
    MaintenanceLog log;
    log.schedule(1, "Смазка", Money::fromUnits(100), day(2026, 11, 20));
    log.schedule(2, "Тормоза", Money::fromUnits(500), day(2026, 11, 30));
    CHECK(log.pendingCount() == 2);
    CHECK(log.overdueTasks(day(2026, 11, 25)).size() == 1);
    CHECK(log.tasksForItem(2).size() == 1);
    log.completeTask(1, Money::fromUnits(120));
    CHECK(log.task(1).isDone());
    CHECK(log.totalCost() == Money::fromUnits(120));
    CHECK(log.pendingCount() == 1);
    log.task(2).start();
    log.completeTask(2, Money::fromUnits(10));
    CHECK(log.totalCost() == Money::fromUnits(130));
    CHECK_THROWS_AS(log.task(9), InvalidStateException);
}

TEST_CASE("InsurancePolicy: coverage", "[insurance]") {
    const InsurancePolicy policy(1, 7, 80, Money::fromUnits(200), support::periodOf(day(2026, 11, 18), 5));
    CHECK(policy.isActiveOn(day(2026, 11, 20)));
    CHECK_FALSE(policy.isActiveOn(day(2026, 12, 20)));
    CHECK(policy.coveredAmount(Money::fromUnits(1000)) == Money::fromUnits(800));
    CHECK(policy.uncoveredAmount(Money::fromUnits(1000)) == Money::fromUnits(200));
    CHECK(InsurancePolicy::premiumFor(Money::fromUnits(1000)) == Money::fromUnits(80));
    CHECK(policy.id() == 1);
    CHECK(policy.contractId() == 7);
    CHECK(policy.coveragePercent() == 80);
    CHECK(policy.premium() == Money::fromUnits(200));
    CHECK(policy.validPeriod().lengthInDays() == 5);
    CHECK_THROWS_AS(InsurancePolicy(1, 1, 0, Money(1), support::periodOf(day(2026, 11, 18), 5)), PaymentException);
    CHECK_THROWS_AS(InsurancePolicy(1, 1, 101, Money(1), support::periodOf(day(2026, 11, 18), 5)), PaymentException);
}

TEST_CASE("DamageClaim: review", "[claim]") {
    DamageClaim claim(1, 7, report(50, true), Money::fromUnits(500));
    CHECK(claim.status() == ClaimStatus::Open);
    claim.assess(Money::fromUnits(600));
    CHECK(claim.estimatedCost() == Money::fromUnits(600));
    claim.reject();
    CHECK(claim.status() == ClaimStatus::Rejected);
    CHECK_THROWS_AS(claim.approve(), InvalidStateException);
    CHECK_THROWS_AS(claim.reject(), InvalidStateException);
    CHECK_THROWS_AS(claim.assess(Money(1)), InvalidStateException);
    CHECK(claim.id() == 1);
    CHECK(claim.contractId() == 7);
    CHECK(claim.report().isDamaged());
}

TEST_CASE("DamageClaim: settlement from deposit and insurance", "[claim]") {
    Deposit deposit(Money::fromUnits(400));
    deposit.hold();
    DamageClaim claim(1, 7, report(50, true), Money::fromUnits(1000));
    CHECK_THROWS_AS(claim.settle(deposit, nullptr, support::today()), InvalidStateException);
    claim.approve();
    const InsurancePolicy policy(1, 7, 50, Money(1), support::periodOf(day(2026, 11, 18), 5));
    const Money extra = claim.settle(deposit, &policy, support::today());
    CHECK(extra == Money::fromUnits(100));
    CHECK(deposit.withheld() == Money::fromUnits(400));
    CHECK(claim.status() == ClaimStatus::Settled);
}

TEST_CASE("DamageClaim: without insurance", "[claim]") {
    Deposit deposit(Money::fromUnits(400));
    deposit.hold();
    DamageClaim claim(1, 7, report(50, true), Money::fromUnits(300));
    claim.approve();
    CHECK(claim.settle(deposit, nullptr, support::today()).isZero());
    CHECK(deposit.withheld() == Money::fromUnits(300));
}

TEST_CASE("DamageClaim: insurance not active", "[claim]") {
    Deposit deposit(Money::fromUnits(100));
    deposit.hold();
    DamageClaim claim(1, 7, report(50, true), Money::fromUnits(300));
    claim.approve();
    const InsurancePolicy expired(1, 7, 50, Money(1), support::periodOf(day(2026, 1, 1), 5));
    CHECK(claim.settle(deposit, &expired, support::today()) == Money::fromUnits(200));
}

TEST_CASE("Employee: tenure, salary, dismissal", "[employee]") {
    Employee worker(1, "Пётр", "Кассир", Money::fromUnits(40000), day(2020, 6, 1));
    CHECK(worker.yearsOfService(day(2026, 6, 1)) == 6);
    CHECK(worker.yearsOfService(day(2026, 5, 31)) == 5);
    CHECK(worker.yearsOfService(day(2026, 1, 1)) == 5);
    CHECK(worker.annualSalary() == Money::fromUnits(480000));
    worker.raiseSalary(10);
    CHECK(worker.monthlySalary() == Money::fromUnits(44000));
    CHECK_THROWS_AS(worker.raiseSalary(0), InvalidCustomerDataException);
    CHECK(worker.isActive());
    worker.dismiss();
    CHECK_FALSE(worker.isActive());
    CHECK_THROWS_AS(worker.dismiss(), InvalidStateException);
    CHECK(worker.id() == 1);
    CHECK(worker.name() == "Пётр");
    CHECK(worker.position() == "Кассир");
    CHECK(worker.hiredOn() == day(2020, 6, 1));
}

TEST_CASE("Employee: invalid data", "[employee]") {
    CHECK_THROWS_AS(Employee(1, "", "Кассир", Money(1), day(2020, 1, 1)), InvalidCustomerDataException);
    CHECK_THROWS_AS(Employee(1, "П", "", Money(1), day(2020, 1, 1)), InvalidCustomerDataException);
    CHECK_THROWS_AS(Employee(1, "П", "К", Money(0), day(2020, 1, 1)), InvalidCustomerDataException);
}

TEST_CASE("Manager: approval of discounts and rentals", "[manager]") {
    Manager manager(2, "Ольга", Money::fromUnits(80000), day(2018, 1, 1), 15);
    CHECK(manager.position() == "Менеджер");
    CHECK(manager.canApproveDiscount(15));
    CHECK_FALSE(manager.canApproveDiscount(16));
    manager.approveDiscount(10);
    CHECK(manager.approvedCount() == 1);
    CHECK_THROWS_AS(manager.approveDiscount(50), InvalidPromoCodeException);
    CHECK(manager.discountLimitPercent() == 15);
    const auto customer = support::customer();
    const auto bike = support::bicycle();
    CHECK(manager.approveRental(*customer, *bike, support::today()));
    CHECK(manager.approvedCount() == 2);
    customer->block("долг");
    CHECK_FALSE(manager.approveRental(*customer, *bike, support::today()));
    manager.dismiss();
    customer->unblock();
    CHECK_FALSE(manager.approveRental(*customer, *bike, support::today()));
}

TEST_CASE("Technician: inspection and maintenance", "[technician]") {
    Technician technician(3, "Сергей", Money::fromUnits(60000), day(2019, 1, 1), "Велосипеды");
    const auto bike = support::bicycle();
    CHECK(technician.position() == "Техник");
    CHECK(technician.canService(*bike));
    CHECK_FALSE(technician.canService(*support::car()));
    const ConditionReport fine = technician.inspect(*bike, support::today());
    CHECK_FALSE(fine.requiresRepair());
    bike->addWear(80);
    CHECK(technician.inspect(*bike, support::today()).requiresRepair());
    CHECK(technician.inspectionsDone() == 2);
    CHECK(technician.specialization() == "Велосипеды");
    bike->markRented();
    CHECK_THROWS_AS(technician.inspect(*bike, support::today()), InvalidStateException);
}

TEST_CASE("Technician: performing repairs", "[technician]") {
    Technician technician(3, "Сергей", Money::fromUnits(60000), day(2019, 1, 1), "Велосипеды");
    const auto bike = support::bicycle();
    bike->sendToMaintenance();
    MaintenanceTask task(1, 1, "Ремонт", Money::fromUnits(100), day(2026, 11, 25));
    technician.performMaintenance(task, *bike, Money::fromUnits(150));
    CHECK(task.isDone());
    CHECK(bike->isAvailable());
}

TEST_CASE("RentalPoint: staff and working hours", "[point]") {
    RentalPoint point("Центр", support::address(), 9, 21);
    CHECK(point.isOpenAt(9));
    CHECK(point.isOpenAt(20));
    CHECK_FALSE(point.isOpenAt(21));
    CHECK_FALSE(point.isOpenAt(8));
    CHECK(point.findManager() == nullptr);
    const auto manager = std::make_shared<Manager>(1, "Ольга", Money::fromUnits(80000), day(2018, 1, 1), 15);
    const auto worker = std::make_shared<Employee>(2, "Пётр", "Кассир", Money::fromUnits(40000), day(2020, 1, 1));
    point.hire(manager);
    point.hire(worker);
    CHECK_THROWS_AS(point.hire(worker), InvalidStateException);
    CHECK(point.staffCount() == 2);
    CHECK(point.monthlyPayroll() == Money::fromUnits(120000));
    CHECK(point.findManager() == manager);
    point.dismiss(1);
    CHECK(point.staffCount() == 1);
    CHECK(point.monthlyPayroll() == Money::fromUnits(40000));
    CHECK(point.findManager() == nullptr);
    CHECK_THROWS_AS(point.dismiss(99), InvalidStateException);
}

TEST_CASE("RentalPoint: data and inventory", "[point]") {
    RentalPoint point("Центр", support::address(), 9, 21);
    point.inventory().add(support::bicycle());
    const RentalPoint& constRef = point;
    CHECK(constRef.inventory().size() == 1);
    CHECK(point.name() == "Центр");
    CHECK(point.address().city() == "Москва");
    CHECK(point.openingHour() == 9);
    CHECK(point.closingHour() == 21);
    CHECK_THROWS_AS(RentalPoint("", support::address(), 9, 21), InvalidPeriodException);
    CHECK_THROWS_AS(RentalPoint("X", support::address(), 21, 9), InvalidPeriodException);
    CHECK_THROWS_AS(RentalPoint("X", support::address(), 9, 25), InvalidPeriodException);
    CHECK_THROWS_AS(RentalPoint("X", support::address(), -1, 9), InvalidPeriodException);
}

TEST_CASE("HandoverAct: signing", "[handover]") {
    const auto employee = std::make_shared<Employee>(2, "Пётр", "Кассир", Money::fromUnits(40000), day(2020, 1, 1));
    HandoverAct act(contract(), employee, report(10, true), support::today());
    CHECK_FALSE(act.isSigned());
    CHECK(act.hasDamage());
    act.sign();
    CHECK(act.isSigned());
    CHECK_THROWS_AS(act.sign(), InvalidStateException);
    CHECK(act.contract()->id() == 1);
    CHECK(act.employee() == employee);
    CHECK(act.report().itemId() == 1);
    CHECK(act.date() == support::today());
    employee->dismiss();
    HandoverAct second(contract(), employee, report(), support::today());
    CHECK_THROWS_AS(second.sign(), InvalidStateException);
    CHECK_FALSE(second.hasDamage());
}

TEST_CASE("ReturnReport: overdue and penalties", "[return]") {
    ReturnReport onTime(contract(), day(2026, 11, 22), report());
    CHECK_FALSE(onTime.isLate());
    CHECK(onTime.lateDays() == 0);
    ReturnReport late(contract(), day(2026, 11, 26), report(10, true));
    CHECK(late.isLate());
    CHECK(late.lateDays() == 3);
    CHECK(late.hasDamage());
    late.addPenalty(Penalty(1, "Просрочка", Money::fromUnits(300)));
    Penalty waived(1, "Прощено", Money::fromUnits(100));
    waived.waive();
    late.addPenalty(waived);
    CHECK(late.totalPenalties() == Money::fromUnits(300));
    CHECK(late.penalties().size() == 2);
    CHECK(late.contract()->id() == 1);
    CHECK(late.returnedOn() == day(2026, 11, 26));
    CHECK(late.report().wearLevel() == 10);
}
