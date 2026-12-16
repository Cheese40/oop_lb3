#ifndef STATUSES_INTERFACES_CONST_STATUS_VISITOR_H_
#define STATUSES_INTERFACES_CONST_STATUS_VISITOR_H_

class SlowdownStatus;
class OverloadStatus;
class BurningStatus;
class ShieldStatus;

class ConstStatusVisitor {
public:
	virtual ~ConstStatusVisitor() = default;

	virtual void Visit(const SlowdownStatus&) = 0;
	virtual void Visit(const OverloadStatus&) = 0;
	virtual void Visit(const BurningStatus&) = 0;
	virtual void Visit(const ShieldStatus&) = 0;
};

#endif