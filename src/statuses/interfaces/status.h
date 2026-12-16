#ifndef STATUSES_INTERFACES_STATUS_H_
#define STATUSES_INTERFACES_STATUS_H_

#include "statuses/status_snapshot.h"
#include "types/types.h"

class ConstStatusVisitor;

class Status {
public:
	virtual ~Status() = default;

	virtual StatusType type() const = 0;
	virtual bool is_expired() const = 0;
	virtual void MergeWith(const Status* incoming) = 0;
	virtual StatusSnapshot ToSnapshot() const = 0;

	virtual void Accept(ConstStatusVisitor& visitor) const = 0;
};

#endif