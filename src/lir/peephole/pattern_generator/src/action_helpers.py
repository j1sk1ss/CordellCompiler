from src.config import GeneratorConfig
from src.factories import TempNameFactory
from src.operands import OperandEmitter
from src.pattern import Instruction, Pattern


class ActionHelpers:
    def __init__(
        self,
        config: GeneratorConfig,
        operands: OperandEmitter,
        temps: TempNameFactory,
    ) -> None:
        self.config = config
        self.operands = operands
        self.temps = temps

    def release_if_unaliased(
        self,
        pointer_expression: str,
        base_ptr: str,
        free_function: str,
        extra_live_pointers: list[str] | None = None,
    ) -> list[str]:
        guards = [pointer_expression]
        for live_ptr in self.operands.arg_ptrs(base_ptr):
            guards.append(f"{pointer_expression} != {live_ptr}")
        for live_ptr in extra_live_pointers or []:
            guards.append(f"{pointer_expression} != {live_ptr}")

        joined = " && ".join(guards)
        return [
            f"if ({joined}) {{",
            f"    {free_function}({pointer_expression});",
            "}",
        ]

    def capture_match_sources(
        self,
        action_lines: list[str],
        match_var_map: dict[str, str],
    ) -> dict[str, str]:
        source_map: dict[str, str] = {}
        for var_name, pointer in match_var_map.items():
            temp_name = self.temps.create(f"src_{var_name}")
            action_lines.append(f"lir_subject_t* {temp_name} = {pointer};")
            source_map[var_name] = temp_name
        return source_map

    def capture_needed_match_opcodes(
        self,
        action_lines: list[str],
        pattern: Pattern,
    ) -> dict[int, str]:
        opcode_map: dict[int, str] = {}
        needed_indices: set[int] = set()

        for replace_index, replace_instruction in enumerate(pattern.replace):
            source_index = self.replacement_opcode_source_index(
                pattern,
                replace_instruction,
                replace_index,
            )
            if source_index is not None:
                needed_indices.add(source_index)

        for instruction_index in range(len(pattern.match)):
            temp_name = self.temps.create(f"match_op_{instruction_index}")
            if instruction_index in needed_indices:
                instruction_ptr = self.config.instr_ptr(instruction_index)
                action_lines.append(
                    f"lir_operation_t {temp_name} = {instruction_ptr}->op;"
                )
                opcode_map[instruction_index] = temp_name

        return opcode_map

    def capture_match_live_subjects(
        self,
        action_lines: list[str],
        pattern: Pattern,
    ) -> list[str]:
        keep: list[str] = []
        for instruction_index in range(len(pattern.match)):
            base_ptr = self.config.instr_ptr(instruction_index)
            for arg_index in range(3):
                temp_name = self.temps.create(
                    f"keep_{instruction_index}_{arg_index}"
                )
                arg_ptr = self.operands.arg_ptr(base_ptr, arg_index)
                action_lines.append(f"lir_subject_t* {temp_name} = {arg_ptr};")
                keep.append(temp_name)
        return keep

    def live_arg_indices(self, instruction: Instruction) -> set[int]:
        live: set[int] = set()

        for hidden_index, explicit_index in self.operands.hidden_alias_pairs(
            instruction
        ):
            if hidden_index < 3:
                live.add(hidden_index)
            if explicit_index < 3:
                live.add(explicit_index)

        first_explicit = self.operands.first_explicit_operand_index(instruction)
        for index, operand in enumerate(instruction.operands):
            if not operand or index >= 3 or index < first_explicit:
                continue
            live.add(index)

        return live

    def clear_dead_args(
        self,
        action_lines: list[str],
        instruction: Instruction,
        base_ptr: str,
        free_function: str,
        protected_pointers: list[str],
    ) -> None:
        live = self.live_arg_indices(instruction)
        for index in range(3):
            if index in live:
                continue

            arg_ptr = self.operands.arg_ptr(base_ptr, index)
            old_temp = self.temps.create("old")
            action_lines.append(f"lir_subject_t* {old_temp} = {arg_ptr};")
            action_lines.append(f"if ({old_temp}) {{")
            action_lines.append(f"    {arg_ptr} = NULL;")
            action_lines.append("    optimized = 1;")
            release_lines = self.release_if_unaliased(
                old_temp,
                base_ptr,
                free_function,
                protected_pointers,
            )
            for line in release_lines:
                action_lines.append(
                    f"    {line}" if line != "}" else "    }"
                )
            action_lines.append("}")

    def build_full_match_var_map(self, pattern: Pattern) -> dict[str, str]:
        merged: dict[str, str] = {}
        for instruction_index, instruction in enumerate(pattern.match):
            if not instruction.operands:
                continue
            base_ptr = self.config.instr_ptr(instruction_index)
            current = self.operands.setup_var_map(instruction, base_ptr)
            for var_name, pointer in current.items():
                merged[var_name] = pointer
        return merged

    def replacement_opcode_source_index(
        self,
        pattern: Pattern,
        replace_instruction: Instruction,
        replace_index: int = 0,
    ) -> int | None:
        opcodes = self.config.opcodes(replace_instruction.mnemonic)
        if not opcodes:
            raise ValueError(
                f"Mnemonic {replace_instruction.mnemonic} not found!"
            )

        if len(opcodes) == 1:
            return None

        if (
            replace_index < len(pattern.match)
            and pattern.match[replace_index].mnemonic
            == replace_instruction.mnemonic
        ):
            return replace_index

        for index, instruction in enumerate(pattern.match):
            if instruction.mnemonic == replace_instruction.mnemonic:
                return index

        return None

    def replacement_opcode_expression(
        self,
        pattern: Pattern,
        replace_instruction: Instruction,
        replace_index: int,
        match_opcode_map: dict[int, str],
    ) -> str:
        opcodes = self.config.opcodes(replace_instruction.mnemonic)
        if not opcodes:
            raise ValueError(
                f"Mnemonic {replace_instruction.mnemonic} not found!"
            )

        source_index = self.replacement_opcode_source_index(
            pattern,
            replace_instruction,
            replace_index,
        )
        if source_index is not None:
            return match_opcode_map[source_index]

        return opcodes[0]
