from src.config import GeneratorConfig
from src.pattern import Instruction, Operand, OperandType


class OperandEmitter:
    def __init__(self, config: GeneratorConfig) -> None:
        self.config = config

    def arg_ptr(self, base_ptr: str, logical_index: int) -> str:
        return f"{base_ptr}->{self.config.arg_name(logical_index)}"

    def arg_ptrs(self, base_ptr: str) -> list[str]:
        return [self.arg_ptr(base_ptr, index) for index in range(3)]

    def canonical_operand_ptr(
        self,
        instruction: Instruction,
        base_ptr: str,
        operand_index: int,
    ) -> str:
        for hidden_index, explicit_index in self.hidden_alias_pairs(instruction):
            if explicit_index == operand_index:
                return self.arg_ptr(base_ptr, hidden_index)
        return self.arg_ptr(base_ptr, operand_index)

    def used_args_count(self, instruction: Instruction) -> int:
        return self.config.used_args(instruction.mnemonic)

    def first_explicit_operand_index(self, instruction: Instruction) -> int:
        return self.used_args_count(instruction)

    def hidden_alias_pairs(
        self,
        instruction: Instruction,
    ) -> list[tuple[int, int]]:
        used_args = self.used_args_count(instruction)
        pairs: list[tuple[int, int]] = []

        for hidden_index in range(used_args):
            explicit_index = used_args + hidden_index
            if explicit_index >= len(instruction.operands):
                continue
            if instruction.operands[explicit_index] is not None:
                pairs.append((hidden_index, explicit_index))

        return pairs

    def setup_var_map(
        self,
        instruction: Instruction,
        base_ptr: str = "lh",
    ) -> dict[str, str]:
        var_map: dict[str, str] = {}
        first_explicit = self.first_explicit_operand_index(instruction)

        for index, operand in enumerate(instruction.operands):
            if index < first_explicit:
                continue
            if not operand or not operand.var_name or index >= 3:
                continue
            if operand.var_name not in var_map:
                var_map[operand.var_name] = self.canonical_operand_ptr(
                    instruction,
                    base_ptr,
                    index,
                )

        return var_map

    def type_condition(self, operand: Operand, arg_name: str) -> str | None:
        type_names = self.config.type_names(operand.type.value)
        if not type_names:
            return None
        if len(type_names) == 1:
            return f"{arg_name}->t == {type_names[0]}"
        joined = " || ".join(
            f"{arg_name}->t == {type_name}" for type_name in type_names
        )
        return f"({joined})"

    def operand_condition(
        self,
        operand: Operand,
        arg_name: str,
    ) -> str | None:
        if operand.type == OperandType.REG:
            if operand.var_name is not None and operand.value is None:
                return self.type_condition(operand, arg_name)
            return f"{arg_name}->reg->reg == {operand.value.upper()}"

        if operand.type == OperandType.AREG:
            return self.type_condition(operand, arg_name)

        if operand.type == OperandType.CONST:
            if operand.var_name is not None and operand.value is None:
                return self.type_condition(operand, arg_name)
            try:
                if operand.value.startswith("0x"):
                    value = int(operand.value, 16)
                elif operand.value.startswith("0b"):
                    value = int(operand.value[2:], 2)
                else:
                    value = int(operand.value)
            except ValueError as error:
                raise ValueError(
                    "There is no constant value for 'const' keyword!"
                ) from error
            type_condition = self.type_condition(operand, arg_name)
            atoi = self.config.function("atoi")
            return f"({type_condition} && {atoi}({arg_name}) == {value})"

        if operand.type in (
            OperandType.ACONST,
            OperandType.MEM,
            OperandType.OBJ,
        ):
            return self.type_condition(operand, arg_name)

        if operand.type == OperandType.LABEL:
            if operand.var_name is None and operand.value is not None:
                raise ValueError(
                    "Literal label matching is not supported yet, "
                    "use label_<n> variables."
                )
            return self.type_condition(operand, arg_name)

        raise KeyError("Unknown operation type!")

    def instruction_condition(
        self,
        instruction: Instruction,
        base_ptr: str = "lh",
    ) -> str:
        conditions: list[str] = []

        for index, operand in enumerate(instruction.operands):
            if not operand or index >= 3:
                continue
            arg_name = self.arg_ptr(base_ptr, index)
            condition = self.operand_condition(operand, arg_name)
            if condition:
                conditions.append(arg_name)
                conditions.append(condition)

        equals = self.config.function("equals")
        for hidden_index, explicit_index in self.hidden_alias_pairs(instruction):
            explicit_operand = instruction.operands[explicit_index]
            hidden_ptr = self.arg_ptr(base_ptr, hidden_index)
            explicit_ptr = self.arg_ptr(base_ptr, explicit_index)

            hidden_condition = self.operand_condition(
                explicit_operand,
                hidden_ptr,
            )
            if hidden_condition:
                conditions.append(hidden_ptr)
                conditions.append(hidden_condition)

            if equals:
                conditions.append(f"{equals}({hidden_ptr}, {explicit_ptr})")

        return " &&\n".join(conditions) if conditions else "1"

    def explicit_equalities(
        self,
        instruction: Instruction,
        base_ptr: str,
    ) -> list[str]:
        equals = self.config.function("equals")
        if not equals:
            return []

        equalities: list[str] = []
        seen: dict[str, str] = {}
        first_explicit = self.first_explicit_operand_index(instruction)

        for index, operand in enumerate(instruction.operands):
            if not operand or index < first_explicit or index >= 3:
                continue
            if not operand.var_name:
                continue

            pointer = self.arg_ptr(base_ptr, index)
            if operand.var_name in seen:
                equalities.append(f"{equals}({seen[operand.var_name]}, {pointer})")
            else:
                seen[operand.var_name] = pointer

        return equalities

    @staticmethod
    def apply_template(template: str, *args: str) -> str:
        result = template
        for index, arg in enumerate(args, start=1):
            result = result.replace(f"%{index}", arg)
        return result
