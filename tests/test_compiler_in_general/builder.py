import subprocess
import shlex
import os
import sys

from pathlib import Path
from dataclasses import dataclass

def default_compiler() -> str:
    return os.environ.get('CC') or ('gcc-14' if sys.platform == 'darwin' else 'gcc')

@dataclass
class CCBuilderConfig:
    include: str
    target: str
    config: dict
    compiler: str

class CCBuilder:
    """ CordellCompiler builder is the main builder class
    for a binary file building.
    """
    def __init__(self, settings: CCBuilderConfig) -> None:
        self.settings: CCBuilderConfig = settings
    
    def _expand_sources(self, source_patterns: list) -> list:
        """Collect all files from the provided paths. 

        Args:
            source_patterns (list): The list of path to directories or files.

        Returns:
            list: Expanded list with all essential files.
        """
        source_files = []
        for pattern in source_patterns:
            matched_files = list(Path(self.settings.include).glob(pattern))
            if not matched_files:
                print(f"Warning: No files found for pattern {pattern}")
                
            source_files.extend(str(f) for f in matched_files)
            
        return source_files

    def _pkg_config_flags(self, packages: list[str], flag: str) -> list[str] | None:
        flags: list[str] = []
        for package in packages:
            try:
                result = subprocess.run(
                    ['pkg-config', flag, package],
                    capture_output=True,
                    text=True
                )
            except Exception as e:
                print(f"Error while querying pkg-config for {package}: {e}")
                return None

            if result.returncode != 0:
                print(f"pkg-config failed for {package}:")
                print(result.stderr)
                return None

            flags.extend(shlex.split(result.stdout))

        return flags

    def build(
        self, test_file: str, output_dir: str, extra_flags: list = [], show_logs: bool = True
    ) -> str | None:
        macros = [ f"-D{macro}" for macro in self.settings.config.get('macros', []) ] + [ f"-{flag}" for flag in extra_flags ]
        source_files = self._expand_sources(self.settings.config.get('sources', []))
        pkg_config_packages = self.settings.config.get('pkg_config', [])
        pkg_cflags = self._pkg_config_flags(pkg_config_packages, '--cflags')
        pkg_ldflags = self._pkg_config_flags(pkg_config_packages, '--libs')
        if pkg_cflags is None or pkg_ldflags is None:
            return None
        
        if show_logs:
            print(f"CCBuilder.build, macro={macros}, source_files={' '.join(source_files[:3])} ... [{len(source_files) - 4} more files]") 
        
        if not source_files:
            print(f"Error: No source files found for test {self.settings.target}")
            return None
        
        output_file: Path = Path(output_dir) / f"test_{self.settings.target}"
        base_flags: list = [
            f'-I{self.settings.include}include',
            f'-I{self.settings.include}tests/std_utesting',
            f'-I{self.settings.include}tests/code_utesting',
            '-g',
            '-std=gnu11',
            '-Wall',
            '-Wextra',
            '-Wno-int-conversion',
        ]
        
        if show_logs:
            print(f"Building test: {self.settings.target}")
            print(f"Output: {output_file}")
            print(f"Macros: {', '.join(self.settings.config.get('macros', []))}")
            print(f"Sources: {len(source_files)} files")
        
        command: list = shlex.split(self.settings.compiler) + base_flags + pkg_cflags + macros + [ test_file ] + source_files + [ '-o', str(output_file) ] + pkg_ldflags
        
        if show_logs:
            print(f"Command: {' '.join(command[:5])} ... [{len(command) - 6} more args]")
            print("-" * 50)
        
        try:
            result = subprocess.run(command, capture_output=True, text=True)
            if result.returncode != 0:
                print(f"Compilation failed for {self.settings.target}:")
                print(result.stderr)
                return None
            else:
                if show_logs:
                    print(f"Successfully built {self.settings.target}")
                    print(result.stderr)
                return output_file
        except Exception as e:
            print(f"Error during compilation of {self.settings.target}: {e}")
            return None
        
