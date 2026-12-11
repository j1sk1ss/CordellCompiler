from src.action_helpers import ActionHelpers
from src.factories import TempNameFactory
from src.pattern import Operand, OperandType


class OperandAssigner:
    def __init__(
        self,
        helpers: ActionHelpers,
        temps: TempNameFactory,
    ) -> None:
        self.helpers = helpers
        self.temps = temps

    @staticmethod
    def const_value_to_c_expression(operand: Operand) -> str | None:
        if operand.type != OperandType.CONST or not operand.value:
            return None

        try:
            if operand.value.startswith("0x"):
                value = int(operand.value, 16)
            elif operand.value.startswith("0b"):
                value = int(operand.value[2:], 2)
            else:
                value = int(operand.value)
        except ValueError:
            return None

        return f"LIR_SUBJ_CONST({value})"

    def assign(
        self,
        action_lines: list[str],
        dest_ptr: str,
        operand: Operand,
        source_var_map: dict[str, str],
        base_ptr: str,
        free_function: str,
        assigned_ptrs: set[str],
        protected_ptrs: list[str],
    ) -> None:
        if dest_ptr in assigned_ptrs:
            return

        if operand.var_name and operand.var_name in source_var_map:
            src_ptr = source_var_map[operand.var_name]
            old_temp = self.temps.create("old")
            action_lines.append(f"lir_subject_t* {old_temp} = {dest_ptr};")
            action_lines.append(f"if ({old_temp} != {src_ptr}) {{")
            action_lines.append(f"    {dest_ptr} = {src_ptr};")
            action_lines.append("    optimized = 1;")
            release_lines = self.helpers.release_if_unaliased(
                old_temp,
                base_ptr,
                free_function,
                protected_ptrs,
            )
            for line in release_lines:
                action_lines.append(
                    f"    {line}" if line != "}" else "    }"
                )
            action_lines.append("}")
            assigned_ptrs.add(dest_ptr)
            return

        const_expression = self.const_value_to_c_expression(operand)
        if const_expression:
            old_temp = self.temps.create("old")
            action_lines.append(f"lir_subject_t* {old_temp} = {dest_ptr};")
            action_lines.append(f"{dest_ptr} = {const_expression};")
            action_lines.append("optimized = 1;")
            action_lines.extend(
                self.helpers.release_if_unaliased(
                    old_temp,
                    base_ptr,
                    free_function,
                    protected_ptrs,
                )
            )
            assigned_ptrs.add(dest_ptr)
