Version 3.1.1
-------------

- Made ticks counting for 'DDFW' consistent (by removing debugging state
  from 'DDFW_Tagged' and mapping positions to clauses in the debugging
  build instead of embedding clauses in the tags).

- Made two accidentally non-static 'citten' symbols static to finally fix
  the clashing symbols issue when linking both to CaDiCaL and Kissat and
  added a corresponding test.

- Fixed printing of incomplete models with `modelalllits=0`.

- Fixed a performance issue in `activating_all_new_imported_literals`.

- Fixed some compatibility issues with different compilers/platforms.

-------------
Version 3.1.0
-------------

User Facing Changes:

- Removed the `logsort` option (for sorting logging output) as it produced
  issues in combination with memory fuzzing (`configure --memory ...`).

- Build configuration change: `-a` and `--all` now imply `-l`, `-c`, and
  `-s` but remain in `Release` build, i.e., the default optimizing build.
  Before it changed the build to `Debug` build (actually as using `-g`).
  There is further a new `-r` resp.  `--release` option which corresponds to
  the default `Release` and thus is the opposite of `-g` or `--debug` which
  yields a `Debug` build configuration.  The new `-s` or `--symbols` option
  now only sets `-g` as compiler-flag not the GNU specific `-ggdb3` (supported
  by LLVM too) anymore to include a symbol table.  That latter compiler option
  can still be set explicitly (using also `-ggdb3` as configuration option).

- We finally gave up on compressed file writing as we were not able to keep it
  working in a multi-threaded context in a portable way. Note, that due to
  security issues we had to use a 'fork/exec' approach (for writing) which is
  difficult to combine with multi-threading and signal handling.  On MacOS it
  stopped earlier to work but now also we have issues on Ubuntu and thus we
  decided to remove that feature (and the corresponding test) completely.

- Major rework of the literal importing mechanism, making it lazy everywhere.
  Unused variables are not created anymore (more information below).

- For models CaDiCaL now outputs only the literals that are present
  in the problem. The `modelalllits` option allows to get all literals.

- Walk and lucky are now fully compatible with assumptions
  (literals propagated by the assumptions cannot be flipped anymore).

- Lucky will now run if you have assumptions. For frequent incremental short
  calls, this can be prohibitive. Use `--no-luckyassumptions` in that case as
  follows. To limit that effect, when lucky is not effective, it will not be
  executed for the next `luckymininterval` conflicts (and then still only at the
  beginning of the solve call). Set this option to 0, if you want to make sure
  that lucky is executed in each.

- Lucky is now also limited in its runtime (in number of ticks per clauses).
  Set `luckylimitpercls` to a higher value if needed. This limit is mostly
  important for some very large instances (like
  `baseballcover12with23_and2positions`) where lucky has a prohibitive cost.

- Fixed accidental deactivation of local search initially (off by default,
  activation with `-L`), due to a ticks limit of 0. Only noticeable if you run
  the solver with `-L1`.

- By default, all solver techniques support LRUP resolution checking (enabling
  for instance interpolation directly). Exceptions are `factor` which requires
  LRAT with extended resolution (and therefore does not interpolation) and
  `cover`, `instantiate` and `vivifyinst` which all require less strict LRAT
  checking where the antecedents subsume the learned clause.

- Option '-O' accepts negative argument to decrease the amount of inprocessing.
  Before only positive value were supported. Value '0' has no effect.

- The output of the statistics has changed. `stats` now has multiple values, 0
  (few statistics as previously), 1-3 (more statistics), 4 (all statistics,
  similar to old default), 5 (statistics on API calls). Increasing verbosity
  also increases the given `stats` value by that much.
  Related to this, you can now deactivate some metrics with `./configure
  --no-metrics`.

- The `limit` and `ccadical_limit` API calls now takes a 64-bit integers as
  argument instead of int. Only ticks, conflicts, and decisions support integers
  larger than 32-bits. The options local search and preprocessing do not (by API
  contract).

- The option `restoreflush` has been removed, as flushing root-level satisfied
  clauses from the reconstruction stack is not generally correct.

New and Improved Techniques:

- Stronger congruence algorithm by taking more binary clauses into
  account, to produce a few more units.

- Improved performance of congruence closure thanks to a new hash
  table instead of relying on the C++ standard one.

- Improved BVA (`factor`), now includes XOR and ITE factorization
  (`factorxor[ite]`) and considers learned clauses (`factorredundant`).

- New DDFW algorithm for walking. Also removed the walk based on full
  occurrences presented at POS'26, due to its limited effect.

- Equivalent literals substitution (`decompose`) now also works on frozen
  literals: those literals are replaced (but are kept via binary clauses).

- Major rework of literal import:

   + The option `reverse` was renamed `varprioritizefirst`.

   + The function `resize ()` does not declare the variables anymore, it only
     reserves the space (to make allocations more efficient). The variables are
     only declared if you use them (either by adding them or by some other API
     operation like observe ()). This means that the behavior does not change
     anymore by calling resize with more variables than expected.

   + Variable names do not have to be kept anymore internally. There are two
     options controlling the behavior: (i) `varindexorder` uses the order given
     by the input with potentially a different name and (ii) `varkeepname`
     attempts to keep the names given by the input (mostly useful for
     debugging). The order of decision is controlled by `varprioritizefirst`
     (first imported variable = first decision).

- Major rework of the reconstruction stack:
  
  + Improved performance of restoration and extension by separating clause data
    from witness data.

  + Multiple clauses can now share the same witness cube.

  + Added the option `restoredefraglim` to control when clause data is 
    defragmented.

- Major improvements to mobical:

  + Deterministic replaying of traces with user propagator.

  + Statistic summary of mobical runs (`--summary`).

  + API contract fuzzing with `./configure --except-contracts`
    and `mobical --violate`.
  
Developer only:

- We introduced two new options (`elimaggressiveGC` and `walkbinarylimit`) that
  are debug only. There are just useful to trigger more behaviors from
  mobical. The effect is debug only, even if the options exists during in
  release mode for mobical to behave the same.


Version 3.0.1
-------------

- Less disruptive clause import with user propagators due to `elevate`.

- Changed default value for `preprocesslight` and `factor` to zero (off).
  Note that disabling `factor` by default means you now only have to declare
  variables when enabling factor explicitly.

- Improved external terminator reaction time.

- Changed application signal handler to properly terminate the solver.

Version 3.0.0
-------------

Breaking Changes:

- Renamed `get_entrailed_literals` function to `implied` after it became
  deprecated in the 2.2.0 release.  Due to removing the former function from
  the interface it is a breaking change, but the function has the same
  (slightly extended in release 2.2.0) semantics as before and users can just
  replace `get_entrailed_literals` by `implied`.

- Renamed the `reserve` function to `resize` after it became deprecated in the
  2.2.0 release due to its misleading name (cf. semantics of `reserve` and
  `resize` for `std::vector`).  Users can replace in their code simply replace
  `reserve` by `resize` though as semantics of the function did not
  change at all.

- Furthermore, and probably the most severe change, as announced in
  the 2.2.0 release, our incremental version of bounded value addition (aka
  BVA or `factor`) requires changing how variables are treated, particularly
  in the context of incremental SAT solving.

  In principle, variables now have to be declared explicitly (with the
  `declare_more_variables` or `declare_one_more_variable` function) before
  clauses can be added containing them, or a value is asked for them etc.

  This became necessary for proof checking in incremental SAT solving when
  using techniques, such as BVA (`factor`), that rely on the introduction of
  extension variables.  These effectively internal variables necessarily
  have to occur in proofs and have to be distinguished from actual external
  user variables.  Our solution is to force the user to ask the solver for
  unused variable ranges, which avoids overlap with extension variables.

  Only these declared variables can then be used as freely as before.
  However, at this moment, for one-shot-solving there is no usage change,
  nor for the first solving/simplification call to the SAT solver.  The same
  applies if all techniques relying on extension variables are disabled
  (currently when `factor` is disabled).

  But for incremental usage, while keeping `factor` enabled (the default
  since release 3.0.0), the user has to follow this new API contract.
  Disabling `factor` is an alternative, but that can have the consequence to
  reduce solving efficiency, particularly for hard combinatorial benchmarks,
  such as pigeon hole formulas.  We are also already working on further use
  case s of extension variables, for which this new API contract will also
  apply (and then probably already during adding clauses or constraints).

Version 2.2.1
-------------

- Fixed shared compilation build for C part ('kitten.o') to support both
  the static and shared binaries as well as libraries with '--shared'.

- Improved script to build and test all configurations.

- New option `deduplicateallinit` to remove duplicated clauses in the first
  solve call. CaDiCaL 2.1.3 used to do do this in vivification, but does not
  anymore due to stricter limits (reported in issue #147).

- New optional stricter API contract checking:

    * When activating factor only (off by default), you need to use
      `declare_more_variables` or `declare_one_more_variable` in order to use
      new variables (otherwise you get a fatal error message).

    * If you want to prepare your code to follow this new semantics without
      activating factor, you can already set `factorcheck` to 2.

- Various minor fixes including a memory leak in congruence, incorrect update of
  minor statistics, some underflows (including issue #150).

- Deactivated factor for `inccnf` files.

IPASIR-UP Related Changes:

- Many of the requirements of each IPASIR-UP-related solver function have been
  made explicit, and additional input checks have been added for the arguments
  of the related callback functions. Consequently, the solver will terminate
  immediately if incorrect input is provided, in contrast to the previous
  approach where the solver attempted to recover silently from such errors.

- Some examples of implementing external propagators have been added as a
  file `test/api/example_propagators.cpp`. The code comments demonstrate the
  newly introduced error messages that can be triggered by misusing the
  IPASIR-UP interface.

- Users can force backtracking (see the `force_backtrack` function) during the
  `cb_check_found_model` function. Furthermore, the type of the `new_level`
  argument has been changed from `size_t` to `int`, and calling it with an
  incorrect value or in the wrong place triggers an explicit runtime error
  message.

- The functions `remove_observed_var` and `reset_observed_vars` are now
  permitted during solving, but they potentially trigger additional
  backtracking steps, so in certain cases it remains unsupported. However,
  calling them in improper states triggers an explicit runtime error message.

- Some of the explanations and comments around the IPASIR-UP related functions
  have been updated and fixed.

Version 2.2.0
-------------

User Facing Changes:

- ILB interface simplified: instead of having `ilbassumptions` and `ilb`,
  there is now only `ilb` with values `0`, `1` (= only assumptions), and `2`
  (= full reuse).

- The tracer now allows to get equivalent literals during solving.

- Support for compilation of shared library via `./configure -shared`.

- Added `get_statistic_value` to be able to extract some information
  about the current run.

- The `lucky` procedure can now handle assumptions (but not the external
  propagator). Set `luckyassumptions` to false if you do not want that.

- The `val` function now has a Boolean as second argument that checks that
  the variables was declared. The default is the old behavior.  The new
  behavior can be useful for debugging applications.

- Fixed `VeriPB` compatibility issues.

- The `get_entrailed_literals` function became **deprecated** and is going to be
  replaced by the new `implied` function, with the same semantics, except
  that it is now also allowed in the 'SATISFIED' state. The next
  major release will remove `get_entrailed_literals`.

- The `reserve` function became **deprecated** and is going to be replaced
  by the new `resize`  function due to its misleading name (compared to
  `std::vector`).  Users can in their code simply replace `reserve` by
  `resize`.  The next major release will remove `reserve`.

- Bounded variable addition aka `factor` (see below) remains disabled by
  default as it requires a change in incremental usage when enabled.  The
  next major release will (A) enable `factor` by default and accordingly
  (B) require the usage of `var` resp. `declare_more_variables` for adding
  new variables in incremental solving (and keeping `factor` enabled).
  This **breaking-change** is postponed until the next major release.

New and Improved Techniques:

- Congruence closure: detect AND-, XOR-, and ITE-gates encoded into
  the formula and merges equivalent outputs.

- Bounded Variable Addition (BVA) or also called `factor`.

  + Reverse of BVE, searches for clause sets with a certain structure,
    and factors out common variables using extended resolution and new
    variables to derive equisatisfiable clauses which replace the old ones.

  + Warning:  We have `factor` off in the 2.2 release (to avoid breaking API
    changes) but enabling it will break API usage as extension variables can
    not occur in input clauses. The user will need to use `var ()` or
    `declare_more_variables ()` when `factor` is enabled for incremental
    solving to make sure that this does not happen.  We plan to activate
    `factor` by default with the next major release (3.0.0).

- Clausal Sweeping.

  + Introducing the 'kitten' solver to cadical. Enables semantic search
    for equivalences in sub-parts of the formula.

- Ticks for improved scheduling

  + You can now also use ticks to limit the runtime like the
    conflict/decision limit before.

- Improved vivify with a new tier-based scheduling.

- Improved the lucky procedure, by allowing it to do several conflicts and
  finding new units.

- New light-way preprocessing round with lucky, congruence, factor, and
  a new (very limited) BVE (fast elim). Fast elimination is never run
  again and normal BVE is used instead. Lucky is run before and after
  preprocessing.

- Small extension to gate extraction in BVE, now able to extract
  semantic definitions using 'kitten' (use `set ('elimdef', 1)` to enable).

- Improved locals search walk algorithm. We have also ported the version
  from Kissat (relying on full-occurrence list), deactivated by default.

- Binary backbone similarly to `Kissat`.

Version 2.1.3
-------------

- New interface to support propagation of assumptions. The following functions
  are available now:

  + `propagate ()`: Applies unit propagation on the assumptions given to the
    solver previously (supposed to be called instead of `solve ()`).

  + `get_entrailed_literals (std::vector<int> &)`: In case `propagate ()`
    returned `0` (UNKNOWN), this function returns (the subset of) those
    literals that were assigned based on the assumptions and propagation.
    Those assigned literals that are tainted on the reconstruction stack
    (due to some preprocessing) are not returned, thus it is safe to
    combine it with the formula simplifications.

- LIDRUP proofs now include information about queries that returned with
  UNKNOWN result.


Version 2.1.2
-------------

- Fixed version number.

- Reentrant multi-threaded writing of compressed files fixed
  with 'closeform' (using 'pipe|fork|exec|closefrom') on Linux.

- New IPASIR-UP options, with the same default as in 1.1:

   + `exteagerreasons` where the solver eagerly asks for reasons before
     analysing conflicts instead of being lazy (default: eager)

   + `exteagerrecalc` where the solver recalculates the levels on the
     trail before conflict analysis (default: on). Mostly useful if
     the solver provides many propagations in a lazy fashion. Requires
     `exteagerreasons` to be on to have any effect.

- Fix performance regression for incremental SAT solving due to too
  eager garbage collection before any incremental call in favor of
  only doing it during variable elimination

- Fix performance regression for the SAT anniversary track.

- Slight memory usage reduction expected thanks to not allocating some
  internal array only used for proof and external propagator.

- Mobical deterministic compiled with or without logging.

- Fixed memory corruption and leaks when allocation of arena fails
  and further added support in fuzzer to trigger such bad allocations.

Version 2.1.0
-------------

- Major IPASIR-UP increment. Please be aware that some of these
  changes affect the syntax of the API, and thus updating to this
  version of CaDiCaL requires to modify the consuming code to
  accommodate to the new syntax:

  - Notification of assignments is batched into arrays and no more fixed
    flags are passed during notification (`breaking change`)

  - Allow clauses learned from the propagator to be deleted (see
    `is_forgettable` parameter and `are_reasons_forgettable` Boolean flag)
    (`breaking change`)

  - Added support to generate incremental proofs (LIDRUP) while
    using IPASIR-UP

  - Users can force to backtrack during `cb_decide` (see function
    `force_backtrack`)

  - Removed unnecessary notifications of backtrack during
    inprocessing (supposed to solve issue #92).

  - Call again `cb_propagate` if during final model checking a new
    clause is added.

- Added a new interface `FixedAssignmentListener`: Eagerly calls a
  callback whenever a variable is fixed during search.

Version 2.0.0
-------------

- We have now a `contrib` directory and for starters there our
  `CadiCraig` interpolator, which goes through the `Tracer` API.

- We moved back to use the C99 flexible array member feature in
  `Clause` which however is not supported by all C++ compiler
  configurations, particularly if compiling in pedantic mode.
  Therefore the `configure` script checks for support of flexible
  array members and also has a new `--no-flexible` option.

- Added `Dockerfile` to support docker containers.

- Added `--no-status` to skip printing "s SATISFIABLE" or "s
  UNSATISFIABLE". This is useful for online proof checking.

Version 1.9.5
-------------

- Removed an unexpected performance regression on the anniversary track
  due to marking forward strengthened redundant clauses as used.

Version 1.9.4
-------------

- Simplified code by removing reimply again (but keeping ILB).

Version 1.9.3
-------------

- Fixed bogus notification if a user propagator is connected
  with ILB and after local search preprocessing and a second incremental
  call lead to an inconsistent trail to assumption mapping, which might
  have lead to an infinite loop (in very rare cases).

Version 1.9.2
-------------

- Important fixes for ILB, trail-reuse and external propagation with
  assumptions.

- Restored effectiveness of Mobical and improved external mock
  propagator.

- Forced garbage collection of binary clauses before restore.

- Merge internal status and state encodings and made them consistent.

- Disabled non-verbose message if empty clause found in input.

- Improved support for IDRUP.

Version 1.9.1
-------------

- Fixed position of `idrup` option.

Version 1.9.0
-------------

- Clause IDs in binary LRAT proofs are now always signed.

- Internal CNF regression suite also checks LRAT proofs now.

- Improving the OTFS heuristic (properly bumping literals and
  considering that the conflict clause is updated).

- Making progress to formal 1.9 release with minor fixes for
  different platforms and compilers.

- Refine IPASIR-UP based on feedback from users.

Version 1.8.0
-------------

- Explicit `Solver::clause` functions to simplify clause addition.

- More fine-grained handling of printing proof size information by
  adding `bool print = false` flags to the `flush_proof_trace` and
  the `close_proof_trace` API calls.  The former prints the number
  of addition and deletion steps, while the latter prints the size
  of the proof size (and the actual number of bytes if compressed).
  The main effect is that by default printing of proof size disabled
  for API usage but enabled for the stand-alone solver.

Version 1.7.5
-------------

- Decreased verbosity level for printing proof size.

Version 1.7.4
-------------

- As `fork` and `wait` do not exist on Windows writing compressed files
  through `pipe/fork/exec/wait` has to be disabled for Windows cross
  compilation to go through.  Alternatively one could go back to `popen`
  for writing compressed files on Windows which however is not safe and
  therefore we simply decided to disable that feature for windows.
  Compressed file reading still (and as far we are aware safely) uses
  `popen` and thus also compiles for Windows.

Version 1.7.3
-------------

- Replaced the unsafe `popen` approach for compressed file writing
  with an explicit `pipe/fork/exec/waitpid` flow and accordingly
  removed the `--safe` configuration option again.

- Incremental lazy backtracking (ILB) enabled by `--ilb` allows
  to add new clauses incrementally while keeping the assignments
  on the trail.  Also works for assumptions (`--ilbassumptions`).

- Reimplication (`--reimply`) fixes assignment levels of literals by
  "elevating" them (assigning a lower decision level and propagating them
  out-of-order on this lower decision level).  Out-of-order assignments are
  introduced by chronological backtracking, adding external clauses during
  solving (e.g., by a user propagation) or simply by ILB.  Reimplication
  improves quality of learned clauses and potentially shortens search in
  such cases.

- A new proof tracer interface allows to add a proof `Tracer` through the
  API (via `connect_proof_tracer`). This feature allows to use custom
  proof tracers to process clausal proofs on-the-fly while solving.  Both
  proofs steps with proof antecedents (needed for instance for
  interpolation) as well as without (working directly on DRAT level) are
  supported.

- Reworked options for proof tracing to be less confusing.  Support for
  `DRAT`, `LRAT`, `FRAT` and `VeriPB` (with or without antecedents).

Version 1.7.2
-------------

- Configuration option `--safe` disables writing to a file through `popen`
  which makes library usage safer.

Version 1.7.1
-------------

- Added support for `VeriPB` proofs (option `--lrat --lratveripb`).

- Various fixes: LRAT proofs for constrain (which previously were not traced
  correctly); internal-external mapping issues for LRAT (worked for user
  propagator but now also in combination with LRAT); further minor bug
  fixes.

- Added support for LRAT + external propagator in combination.

Version 1.7.0
-------------

- Added native LRAT support.

Version 1.6.0
-------------

- Added IPASIR-UP functions to the API to support external propagation,
  external decisions, and clause addition during search.  For more details
  see the following paper at SAT 2023:

 Katalin Fazekas, Aina Niemetz, Mathias Preiner, Markus Kirchweger, Stefan
 Szeider and Armin Biere. IPASIR-UP: User Propagators for CDCL.

- During decisions the phase set by `void phase (int lit)` has now higher
  precedence than the initial phase set by options `phase` and `forcephase`.

Version 1.5.6
-------------

- Clang formatted all source code (and fixed one failing regression test by
  disabling `otfs` for it).

- Implementing OTFS during conflict analysis (`--otfs`).

- The last literal set by vivification is instantiated (`--vivifyinst`).

- More accurate tracking of binary clauses in watch lists by updating the
  size in watch lists.

Version 1.5.4
-------------

- Picking highest score literal in assumed clause (`constrain`) and caching
  of satisfied literal by moving them to the front.

- Added `bool flippable (int lit)` to API.

- Fixed `val` to return `lit` or `-lit` and not just `-1` and `1`.

- Allowing `fixed` between `constrain` in `mobical`.

- Fixed LZMA magic header.

- Added `bool flip (int lit)` to API.

- Fixed different garbage collection times with and without clause IDs (with
  `./configure -l` or just `./configure`).  This solves issue #44 by John
  Reeves.  At the same time made sure to trigger garbage collection
  independent on the number of clause header bytes by relying on the number
  of garbage literals instead.

- Fixed `mmap` usage for FreeBSD (#48 issue of `yurivict`).

- Removed several compiler warnings when using newer compilers, including
  gcc-11, gcc-12, clang-14, and clang-15.

- Replaced `sprintf` by `snprintf` to avoid warning on MacOS (thanks to
  Marijn for bringing this up).

- Assigning a C `FILE` pointer to `stdout` during initialization fails on
  MacOS and thus separated declaration and initialization.

- Fixed random seed initialization from MAC address issue #47 as used by
  `mobical` which produces segmentation faults (thanks to Sam Bayless for
  pointing this out).

Version 1.5.2
-------------

- Updates to documentation and copyright.

Version 1.5.2
-------------

- More copyright updates in banner.

- Fixed MinGW cross-compilation (see `BUILD.md`).

Version 1.5.1
-------------

- Fixed copyright and added two regression traces.

Version 1.5.0
-------------

- Added `constrain` API call described in our FMCAD'21 paper.

- Replaced `while () push_back ()` with `if () resize ()` idiom (thanks go
  to Alexander Smal for pointing this out).
