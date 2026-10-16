# Plan 45: regression-test the resource checker

Status: complete.

Review finding: the new help checker has no negative regression tests, so a
checker that always succeeds would leave every C++ suite green. Its current scope
is literal top-level C++ help routes and bilingual file/project membership.

Allow an explicit repository fixture root and add disposable positive/negative
checks for missing English/Russian topics, missing manifest membership and absent
routes. Run checker regressions before test builds and state its literal-route
scope in the coverage inventory. Check PowerShell syntax and full Debug/Release,
then make a lowercase commit.

Added an explicit fixture root to the checker and scripts/test-resources.ps1 with
six cases: two valid routes, missing second topic in each language, missing second
manifest entry in each language, and no routes. Every test build runs these cases
before checking the real application's 21 references. Fixtures are unique and
retained under build/tests. The coverage inventory states the literal-route scope.

Validation: checker cases and all 21 real routes pass. Replacing the checker with
an always-success stub is rejected by the negative cases (build/p45-mutation.log).
Full v143 x64 Debug/Release pass (build/p45-{debug,release}.log). PowerShell parsing
and staged whitespace checks pass. CHM compilation/rendering and redirects remain
packaging/runtime qualification limits.

Commit: add negative regressions for packaged help checks.
