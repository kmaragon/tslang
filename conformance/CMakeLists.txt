# Conformance tooling: tsccheck runs the TSCC front end over source
# files and emits one NDJSON diagnostic record per file; the harness in
# harness/run.py pairs those records with the official compiler's
# diagnostics (harness/tsc_diag.mjs, via the typescript npm API).
add_executable(tsccheck tsccheck/main.cpp)
target_link_libraries(tsccheck tscparse tsclex tsccore)

# Opt-in CTest entry. The documented mechanism for this is the
# CONFIGURATIONS property + `ctest -C conformance`, but ctest 4.2 with
# a single-config generator was observed running such tests in every
# configuration — so the gate lives in the harness instead: with
# --require-opt-in it exits 77 (SKIP_RETURN_CODE) unless
# TSCC_CONFORMANCE=1 is in the environment. A plain `ctest` therefore
# reports the test as Skipped; run it explicitly with either
#   ninja run-conformance
#   TSCC_CONFORMANCE=1 ctest -R conformance
# (Needs the pinned typescript package; the harness npm-installs it on
# first use.)
find_package(Python3 COMPONENTS Interpreter REQUIRED)
add_test(NAME conformance
	COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/harness/run.py
			--require-opt-in --tsccheck $<TARGET_FILE:tsccheck>)
set_tests_properties(conformance PROPERTIES SKIP_RETURN_CODE 77)

add_custom_target(run-conformance
	COMMAND ${CMAKE_COMMAND} -E env TSCC_CONFORMANCE=1
			${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/harness/run.py
			--tsccheck $<TARGET_FILE:tsccheck>
	DEPENDS tsccheck
	USES_TERMINAL
	COMMENT "Running the TSCC conformance harness")
