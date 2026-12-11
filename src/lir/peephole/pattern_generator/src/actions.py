from src.action_helpers import ActionHelpers
from src.assignment import OperandAssigner
from src.config import GeneratorConfig
from src.enums import ActionKind
from src.factories import ActionFactory, TempNameFactory
from src.operands import OperandEmitter
from src.pattern import Instruction, Pattern


class ActionEmitter:
    def __init__(
        self,
        config: GeneratorConfig,
        operands: OperandEmitter,
        temps: TempNameFactory,
        helpers: ActionHelpers,
        assigner: OperandAssigner,
    ) -> None:
        self.config = config
        self.operands = operands
        self.temps = temps
        self.helpers = helpers
        self.assigner = assigner

    def apply_actions(
        self,
        pattern: Pattern,
        protected_pointers: list[str],
    ) -> list[str]:
        action_lines: list[str] = []
        free_function = self.config.function("free")
        sqrt_function = self.config.function("sqrt")
        log2_function = self.config.function("log2")

        for index, instruction in enumerate(pattern.replace):
            if not instruction.operands:
                continue

            base_ptr = self.config.instr_ptr(index)
            var_map = self.operands.setup_var_map(instruction, base_ptr)

            for operand_index, operand in enumerate(instruction.operands):
                if not operand or not operand.actions or operand_index >= 3:
                    continue

                dest_ptr = self.operands.arg_ptr(base_ptr, operand_index)
                for action in operand.actions:
                    name = action.get("value")
                    action_kind = ActionFactory.create(name)

                    if action_kind is ActionKind.LOG2 and log2_function:
                        old_temp = self.temps.create("old")
                        action_lines.append(
                            f"lir_subject_t* {old_temp} = {dest_ptr};"
                        )
                        action_lines.append(
                            f"{dest_ptr} = "
                            f"LIR_SUBJ_CONST({log2_function}({old_temp}));"
                        )
                        action_lines.extend(
                            self.helpers.release_if_unaliased(
                                old_temp,
                                base_ptr,
                                free_function,
                                protected_pointers,
                            )
                        )
                        continue

                    if action_kind is ActionKind.SQRT2 and sqrt_function:
                        old_temp = self.temps.create("old")
                        action_lines.append(
                            f"lir_subject_t* {old_temp} = {dest_ptr};"
                        )
                        action_lines.append(
                            f"{dest_ptr} = "
                            f"LIR_SUBJ_CONST({sqrt_function}({old_temp}));"
                        )
                        action_lines.extend(
                            self.helpers.release_if_unaliased(
                                old_temp,
                                base_ptr,
                                free_function,
                                protected_pointers,
                            )
                        )
                        continue

                    template = self.config.action(name)
                    if template:
                        action_lines.append(
                            self.operands.apply_template(
                                template,
                                *var_map.values(),
                            )
                        )

        return action_lines

    def _generate_delete_action(self, pattern: Pattern) -> list[str]:
        action_lines: list[str] = []
        for index in range(len(pattern.match)):
            pointer = self.config.instr_ptr(index)
            action_lines.append(f"if (!{pointer}->unused) {{")
            action_lines.append(f"    {pointer}->unused = 1;")
            action_lines.append("    optimized = 1;")
            action_lines.append("}")
        return action_lines

    def _emit_replacement(
        self,
        action_lines: list[str],
        pattern: Pattern,
        replace_index: int,
        replace_instruction: Instruction,
        source_var_map: dict[str, str],
        match_opcode_map: dict[int, str],
        protected_pointers: list[str],
        free_function: str,
    ) -> None:
        base_ptr = self.config.instr_ptr(replace_index)
        opcode_expression = self.helpers.replacement_opcode_expression(
            pattern,
            replace_instruction,
            replace_index,
            match_opcode_map,
        )

        action_lines.append(f"if ({base_ptr}->op != {opcode_expression}) {{")
        action_lines.append(f"    {base_ptr}->op = {opcode_expression};")
        action_lines.append("    optimized = 1;")
        action_lines.append("}")

        assigned_pointers: set[str] = set()
        first_explicit = self.operands.first_explicit_operand_index(
            replace_instruction
        )
        for operand_index, operand in enumerate(
            replace_instruction.operands
        ):
            if not operand or operand_index >= 3:
                continue
            if operand_index < first_explicit:
                continue

            dest_ptr = self.operands.arg_ptr(base_ptr, operand_index)
            self.assigner.assign(
                action_lines,
                dest_ptr,
                operand,
                source_var_map,
                base_ptr,
                free_function,
                assigned_pointers,
                protected_pointers,
            )

        for hidden_index, explicit_index in self.operands.hidden_alias_pairs(
            replace_instruction
        ):
            explicit_operand = replace_instruction.operands[explicit_index]
            if explicit_operand is None:
                continue
            hidden_ptr = self.operands.arg_ptr(base_ptr, hidden_index)
            self.assigner.assign(
                action_lines,
                hidden_ptr,
                explicit_operand,
                source_var_map,
                base_ptr,
                free_function,
                assigned_pointers,
                protected_pointers,
            )

        self.helpers.clear_dead_args(
            action_lines,
            replace_instruction,
            base_ptr,
            free_function,
            protected_pointers,
        )

    def _emit_removed_matches(
        self,
        action_lines: list[str],
        pattern: Pattern,
    ) -> None:
        for index in range(len(pattern.replace), len(pattern.match)):
            pointer = self.config.instr_ptr(index)
            action_lines.append(f"if (!{pointer}->unused) {{")
            action_lines.append(f"    {pointer}->unused = 1;")
            action_lines.append("    optimized = 1;")
            action_lines.append("}")

    def generate_pattern_action(self, pattern: Pattern) -> list[str]:
        action_lines: list[str] = []
        if not pattern.replace:
            return action_lines

        if len(pattern.replace) == 1 and pattern.replace[0].mnemonic == "delete":
            return self._generate_delete_action(pattern)

        match_var_map = self.helpers.build_full_match_var_map(pattern)
        source_var_map = self.helpers.capture_match_sources(
            action_lines,
            match_var_map,
        )
        match_opcode_map = self.helpers.capture_needed_match_opcodes(
            action_lines,
            pattern,
        )
        protected_pointers = list(source_var_map.values())
        protected_pointers.extend(
            self.helpers.capture_match_live_subjects(action_lines, pattern)
        )
        free_function = self.config.function("free")

        for replace_index, replace_instruction in enumerate(pattern.replace):
            self._emit_replacement(
                action_lines,
                pattern,
                replace_index,
                replace_instruction,
                source_var_map,
                match_opcode_map,
                protected_pointers,
                free_function,
            )

        self._emit_removed_matches(action_lines, pattern)

        extra_actions = self.apply_actions(pattern, protected_pointers)
        if extra_actions:
            action_lines.append("optimized = 1;")
            action_lines.extend(extra_actions)

        return action_lines
