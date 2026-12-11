from typing import Optional

from src.enums import ActionKind, CaseGuard, ConditionKind


class ConditionFactory:
    @staticmethod
    def create(name: str) -> Optional[ConditionKind]:
        try:
            return ConditionKind(name)
        except ValueError:
            return None


class ActionFactory:
    @staticmethod
    def create(name: str) -> Optional[ActionKind]:
        try:
            return ActionKind(name)
        except ValueError:
            return None


class GuardFactory:
    MOVE_OPCODES = {"LIR_iMOV", "LIR_aMOV"}

    @classmethod
    def create(cls, opcodes: list[str]) -> list[CaseGuard]:
        if set(opcodes).issubset(cls.MOVE_OPCODES):
            return [CaseGuard.MOVE_WIDTH]
        return []


class TempNameFactory:
    def __init__(self) -> None:
        self._counter = 0

    def reset(self) -> None:
        self._counter = 0

    def create(self, prefix: str = "tmp") -> str:
        self._counter += 1
        return f"_{prefix}_{self._counter}"
