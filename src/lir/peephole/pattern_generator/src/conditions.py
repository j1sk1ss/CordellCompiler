from src.config import GeneratorConfig
from src.enums import ConditionKind
from src.factories import ConditionFactory
from src.operands import OperandEmitter
from src.pattern import Instruction, OperandType, Pattern
from src.utils import OrderedSet, join_conditions


class PatternConditionEmitter:
    def __init__(
        self,
        config: GeneratorConfig,
        operands: OperandEmitter,
    ) -> None:
        self.config = config
        self.operands = operands

    def opcode_condition(self, instruction: Instruction, base_ptr: str) -> str:
        opcodes = self.config.opcodes(instruction.mnemonic)
        if not opcodes:
            raise ValueError(
                f"Mnemonic {instruction.mnemonic} not found!"
            )
        if len(opcodes) == 1:
            return f"{base_ptr}->op == {opcodes[0]}"
        joined = " || ".join(f"{base_ptr}->op == {opcode}" for opcode in opcodes)
        return f"({joined})"

    def _same_width_condition(
        self,
        instruction: Instruction,
        operand_index: int,
        base_ptr: str,
    ) -> str | None:
        target_ptr = self.operands.canonical_operand_ptr(
            instruction,
            base_ptr,
            operand_index,
        )
        for index, operand in enumerate(instruction.operands):
            if index == operand_index or not operand:
                continue
            if operand.type not in (OperandType.REG, OperandType.AREG):
                continue
            other_ptr = self.operands.canonical_operand_ptr(
                instruction,
                base_ptr,
                index,
            )
            return f"{target_ptr}->size == {other_ptr}->size"
        return None

    def special_condition(
        self,
        name: str,
        instruction: Instruction,
        operand_index: int,
        base_ptr: str,
        pattern: Pattern,
    ) -> str | None:
        kind = ConditionFactory.create(name)
        operand_ptr = self.operands.canonical_operand_ptr(
            instruction,
            base_ptr,
            operand_index,
        )

        if kind is ConditionKind.DEAD_AFTER:
            return (
                "_peephole_subject_dead_after(bb, "
                f"{operand_ptr}, "
                f"{self.config.instr_ptr(len(pattern.match))})"
            )

        if kind is ConditionKind.SAME_WIDTH:
            return self._same_width_condition(
                instruction,
                operand_index,
                base_ptr,
            )

        return None

    def _add_instruction_conditions(
        self,
        conditions: OrderedSet,
        instruction: Instruction,
        base_ptr: str,
    ) -> None:
        conditions.add(self.opcode_condition(instruction, base_ptr))

        instruction_condition = self.operands.instruction_condition(
            instruction,
            base_ptr,
        )
        equalities = self.operands.explicit_equalities(instruction, base_ptr)
        if equalities:
            local_condition = " &&\n".join(equalities)
            if instruction_condition == "1":
                instruction_condition = local_condition
            else:
                instruction_condition = (
                    f"{instruction_condition} &&\n{local_condition}"
                )

        if instruction_condition != "1":
            conditions.add(f"({instruction_condition})")

    def _add_operand_conditions(
        self,
        conditions: OrderedSet,
        pattern: Pattern,
        var_maps: list[dict[str, str]],
    ) -> None:
        for index, instruction in enumerate(pattern.match):
            if not instruction.operands:
                continue

            base_ptr = self.config.instr_ptr(index)
            current_var_map = var_maps[index]

            for operand_index, operand in enumerate(instruction.operands):
                if not operand or not operand.conditions:
                    continue
                for condition in operand.conditions:
                    name = condition.get("value")
                    special = self.special_condition(
                        name,
                        instruction,
                        operand_index,
                        base_ptr,
                        pattern,
                    )
                    if special:
                        conditions.add(special)
                        continue

                    template = self.config.condition(name)
                    if template:
                        conditions.add(
                            self.operands.apply_template(
                                template,
                                *current_var_map.values(),
                            )
                        )

    def _add_var_equalities(
        self,
        conditions: OrderedSet,
        var_maps: list[dict[str, str]],
    ) -> None:
        equals = self.config.function("equals")
        var_to_ptr: dict[str, str] = {}

        for var_map in var_maps:
            for var_name, pointer in var_map.items():
                if var_name in var_to_ptr:
                    conditions.add(
                        f"{equals}({pointer}, {var_to_ptr[var_name]})"
                    )
                else:
                    var_to_ptr[var_name] = pointer

    def pattern_condition(self, pattern: Pattern) -> str:
        if not pattern.match:
            return ""

        conditions = OrderedSet()
        var_maps: list[dict[str, str]] = []

        for index, instruction in enumerate(pattern.match):
            base_ptr = self.config.instr_ptr(index)
            if index:
                conditions.add(base_ptr)

            self._add_instruction_conditions(
                conditions,
                instruction,
                base_ptr,
            )

            if instruction.operands:
                var_maps.append(
                    self.operands.setup_var_map(instruction, base_ptr)
                )
            else:
                var_maps.append({})

        self._add_operand_conditions(conditions, pattern, var_maps)
        self._add_var_equalities(conditions, var_maps)
        return join_conditions(conditions)
