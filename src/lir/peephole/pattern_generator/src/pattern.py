from dataclasses import dataclass, field
from enum import Enum
from typing import Optional


class OperandType(Enum):
    CONST = "const"
    ACONST = "aconst"
    REG = "reg"
    AREG = "areg"
    MEM = "mem"
    OBJ = "obj"
    LABEL = "label"


@dataclass
class Operand:
    type: OperandType
    value: Optional[str] = None
    var_name: Optional[str] = None
    conditions: list[dict] = field(default_factory=list)
    actions: list[dict] = field(default_factory=list)

    def __str__(self) -> str:
        result = []
        if self.var_name:
            result.append(f"{self.type.value}_{self.var_name}")
        elif self.value:
            result.append(f"{self.type.value} {self.value}")
        else:
            result.append(self.type.value)

        if self.conditions:
            result.append(f"[if:{self.conditions}]")
        if self.actions:
            result.append(f"[do:{self.actions}]")

        return " ".join(result)


@dataclass
class Instruction:
    mnemonic: str
    operands: list[Optional[Operand]]

    def __str__(self) -> str:
        operands = ", ".join(str(operand) for operand in self.operands)
        return f"{self.mnemonic} {operands}"


@dataclass
class Pattern:
    match: list[Instruction]
    replace: list[Instruction]
