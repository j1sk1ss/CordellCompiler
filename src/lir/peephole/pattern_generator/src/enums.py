from enum import Enum


class ConditionKind(Enum):
    DEAD_AFTER = "dead_after"
    SAME_WIDTH = "same_width"


class ActionKind(Enum):
    LOG2 = "log2"
    SQRT2 = "sqrt2"


class CaseGuard(Enum):
    MOVE_WIDTH = "move_width"
