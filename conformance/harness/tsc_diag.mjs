// Official-compiler driver: emits structured diagnostics as JSON so the
// harness never scrapes CLI text. Positions are 0-based (the API
// convention, matching TSCC's source_location).
//
// usage: node tsc_diag.mjs <projectDir> <file...>
import { createRequire } from "node:module";
import path from "node:path";
const require = createRequire(import.meta.url);
const ts = require("typescript");

const [projectDir, ...files] = process.argv.slice(2);

function options() {
  const configPath = ts.findConfigFile(projectDir, ts.sys.fileExists);
  if (configPath && !path.relative(projectDir, configPath).startsWith("..")) {
    const parsed = ts.getParsedCommandLineOfConfigFile(
      configPath, {}, {
        ...ts.sys,
        onUnRecoverableConfigFileDiagnostic: d => { throw new Error(ts.flattenDiagnosticMessageText(d.messageText, "\n")); },
      });
    if (parsed) return parsed.options;
  }
  return {
    target: ts.ScriptTarget.ESNext,
    module: ts.ModuleKind.ESNext,
    moduleResolution: ts.ModuleResolutionKind.Bundler,
    jsx: ts.JsxEmit.Preserve,
    resolveJsonModule: true,
    noEmit: true,
  };
}

const program = ts.createProgram(files, options());
const result = { tsVersion: ts.version, files: {} };

function shape(diagnostics) {
  return diagnostics
    .filter(d => d.file && d.start !== undefined)
    .map(d => {
      const pos = d.file.getLineAndCharacterOfPosition(d.start);
      return {
        code: d.code,
        line: pos.line,
        column: pos.character,
        message: ts.flattenDiagnosticMessageText(d.messageText, " "),
      };
    });
}

for (const file of files) {
  const sf = program.getSourceFile(file);
  if (!sf) {
    result.files[file] = { missing: true };
    continue;
  }
  result.files[file] = {
    syntactic: shape(program.getSyntacticDiagnostics(sf)),
    semantic: shape(program.getSemanticDiagnostics(sf)),
  };
}

process.stdout.write(JSON.stringify(result));
