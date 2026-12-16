#ifndef TYPES_RESOURCE_RESOURCE_H_
#define TYPES_RESOURCE_RESOURCE_H_

class Resource {
protected:
	int max_;
	int current_;

	virtual int Clamp(int value);

public:
	Resource(int current, int max);
	virtual ~Resource() = default;

	virtual bool Change(int amount);
	virtual bool can_change(int amount) const;

	void set_current(int new_current);
	void set_max(int new_max);
	void set_max_with_recovery(int new_max);
	virtual void Fill() { current_ = max_; }

	int current() const { return current_; }
	int max() const { return max_; }
};

#endif