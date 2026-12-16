#ifndef ENTITIES_CONST_ENTITY_VISITOR_H_
#define ENTITIES_CONST_ENTITY_VISITOR_H_

class Robot;
class Player;
class Factory;

class ConstEntityVisitor {
public:
	virtual ~ConstEntityVisitor() = default;

	virtual void Visit(const Robot&) = 0;
	virtual void Visit(const Player&) = 0;
	virtual void Visit(const Factory&) = 0;
};

#endif