#include "citten.h"
#include "internal.hpp"
#include "profile.hpp"
#include <algorithm>
#include <cstdint>

namespace CaDiCaL {

extern "C" {
static int cat_terminate (void *data) {
  return ((Internal *) data)->unsat ||
         ((Internal *) data)->constraint_interrupt ||
         ((Internal *) data)->terminated_asynchronously ();
};

static bool c_cb_check_model (void *state) {
  return ((Internal *) state)->citten_cb_check_model ();
}
static int c_cb_propagate (void *state, int level) {
  return ((Internal *) state)->citten_cb_propagate (level);
}
static int c_cb_add_reason_clause_lit (void *state,
                                       int external_propagation,
                                       unsigned *id) {
  return ((Internal *) state)
      ->citten_cb_add_reason_clause_lit (external_propagation, id);
}
static void c_notify_assignment (void *state, int external_literal) {
  return ((Internal *) state)->citten_notify_assignment (external_literal);
}
static void c_notify_backtrack (void *state, int level) {
  return ((Internal *) state)->citten_notify_backtrack (level);
}
static void c_notify_new_decision_level (void *state, int level) {
  return ((Internal *) state)->citten_notify_new_decision_level (level);
}
static void c_trace_derived_clause (void *state, unsigned id, size_t sl,
                                    int *l, size_t al, unsigned *a) {
  ((Internal *) state)->citten_trace_derived_clause (id, sl, l, al, a);
}
static void c_trace_original_clause (void *state, unsigned id, size_t s,
                                     int *l) {
  ((Internal *) state)->citten_trace_original_clause (id, s, l);
}
}

bool Internal::citten_cb_check_model () {
  LOG ("citten_cb_check_model START");
  // TODO?
  LOG (citten_trail, "citten model");
  LOG ("citten_cb_check_model RETURN true");
  return true;
}

int Internal::citten_cb_propagate (int citten_level) {
  LOG ("citten_cb_propagate level %d START", citten_level);
  (void) citten_level;
  if (citten_reverse_levels.size () > (size_t) level) {
    assert (citten_propagated >= (size_t) citten_reverse_levels[level]);
    citten_propagated = citten_reverse_levels[level];
    citten_reverse_levels.resize (level);
  }
  while (!unsat && !constraint_conflict &&
         citten_propagated < citten_trail.size ()) {
    const int lit = citten_trail[citten_propagated++];
    LOG ("citten_cb_propagate citten_trail[%zd] = %s",
         citten_propagated - 1, LOGLIT (lit));
    assert (citten_current_value (constraint_cat, lit) > 0);
    if (val (lit) > 0) {
      assert (!is_decision (lit));
      LOG ("citten_cb_propagate already satisfied %d", lit);
      LOG ("added pseudo decision level");
      assert (citten_reverse_levels.size () == (size_t) level);
      citten_reverse_levels.push_back (citten_propagated - 1);
      new_trail_level (0);
      notify_decision ();
    } else if (val (lit) < 0) {
      LOG ("citten_cb_propagate falsified %d", lit);
      constraint_conflict = -lit;
    } else {
      LOG ("citten_cb_propagate decide %d", lit);
      assert (citten_reverse_levels.size () == (size_t) level);
      citten_reverse_levels.push_back (citten_propagated - 1);
      search_assume_decision (lit);
      while (!unsat && !propagate ())
        analyze ();
      if ((size_t) level < citten_reverse_levels.size ()) {
        citten_propagated = citten_reverse_levels[level];
        citten_reverse_levels.resize (level);
      }
    }
  }
  if (unsat)
    return 0;
  if (constraint_conflict) {
    LOG ("citten_cb_propagate RETURN conflict %d", constraint_conflict);
    assert (val (constraint_conflict) > 0);
    return constraint_conflict;
  }
  int res = 0;
  while (last_shared_constraint < trail.size ()) {
    int tmp = trail[last_shared_constraint++];
    if (!flags (tmp).constrained)
      continue;
    if (is_decision (tmp))
      continue;
    res = tmp;
    break;
  }
  LOG ("citten_cb_propagate RETURN %s", LOGLIT (res));
  assert (!res || val (res) > 0);
  return res;
}

int Internal::citten_cb_add_reason_clause_lit (int external_propagation,
                                               unsigned *id) {
  LOG ("citten_cb_add_reason_clause_lit %d START", external_propagation);
  assert (unsat || val (external_propagation) > 0);
  if (unsat) {
    *id = last_added_original = unsat;
    return 0;
  }
  if (!clause.size ()) {
    analyze_failing_constraint (-external_propagation, false);
    assert (!failing_constraint_idx);
  }
  if (failing_constraint_idx < clause.size ()) {
    const int res = clause[failing_constraint_idx++];
    LOG ("citten_cb_add_reason_clause_lit %d RETURN %d",
         external_propagation, res);
    assert (flags (res).constrained || flags (res).assumed);
    return res;
  }
  *id = last_added_original = clause_id;
  clause.clear ();
  failing_constraint_idx = 0;
  LOG ("citten_cb_add_reason_clause_lit %d RETURN %d", external_propagation,
       0);
  return 0;
}

void Internal::citten_notify_assignment (int external_literal) {
  if (unsat)
    return;
  LOG ("citten_cb_notify_assignment %d START", external_literal);
  LOG ("citten_trail[%zd] = %d", citten_trail.size (), external_literal);
  citten_trail.push_back (external_literal);
  assert (assumed (external_literal) || assumed (-external_literal) ||
          constrained (external_literal));
  LOG ("citten_cb_notify_assignment %d END", external_literal);
}

void Internal::citten_notify_backtrack (int citten_level) {
  if (unsat)
    return;
  if (citten_level < 0) {
    citten_propagated = 0;
    backtrack (0);
    while (!unsat && !propagate ())
      analyze ();
    citten_reverse_levels.clear ();
    citten_levels.clear ();
    citten_trail.clear ();
    constraint_conflict = 0;
    last_shared_constraint = 0;
    return;
  }
  LOG ("citten_cb_notify_backtrack %d START", citten_level);
  assert ((size_t) citten_level < citten_levels.size ());
  const int backtrack_level = citten_levels[citten_level].decision;
  last_shared_constraint = citten_levels[citten_level].seen.trail;
  constraint_conflict = 0;
  // assert (citten_propagated > (size_t)
  // citten_levels[citten_level].trail);
  // TODO: unnecessary?
  if (citten_propagated > (size_t) citten_levels[citten_level].trail)
    citten_propagated = citten_levels[citten_level].trail;
  citten_trail.resize (citten_propagated);
  citten_levels.resize (citten_level);
  if (level <= backtrack_level) {
    LOG ("citten_cb_notify_backtrack %d NO BACKTRACK", citten_level);
    return;
  }
  backtrack (backtrack_level);
  while (!unsat && !propagate ())
    analyze ();
  assert ((size_t) level < citten_reverse_levels.size ());
  if ((size_t) citten_reverse_levels[level] <= citten_propagated)
    citten_propagated = citten_reverse_levels[level];
  assert (citten_reverse_levels.size () >= (size_t) level);
  citten_reverse_levels.resize (level);
  LOG ("citten_cb_notify_backtrack %d END", citten_level);
}

void Internal::citten_notify_new_decision_level (int citten_level) {
  if (unsat)
    return;
  LOG ("citten_cb_notify_new_decision_level %d START", citten_level);
  assert ((size_t) level == citten_reverse_levels.size ());
  assert (citten_propagated == citten_trail.size ());
  citten_levels.emplace_back (level, citten_trail.size ());
  assert (last_shared_constraint == trail.size ());
  citten_levels.back ().seen.trail = trail.size ();
  assert ((size_t) citten_level == citten_levels.size ());
  LOG ("citten_levels[%d] = (%d, %d, %d)", citten_level - 1,
       citten_levels.back ().decision, citten_levels.back ().trail,
       citten_levels.back ().seen.trail);
  LOG ("citten_cb_notify_new_decision_level %d END", citten_level);
  (void) citten_level;
}

void Internal::citten_trace_derived_clause (unsigned id, size_t size_lits,
                                            int *lits, size_t size_ants,
                                            unsigned *antecedents) {
  assert (proof);
  assert (clause.empty ());
  for (int *p = lits; p < lits + size_lits; ++p) {
    clause.push_back (*p);
  }
  if (lrat) {
    for (unsigned *p = antecedents + size_ants; p != antecedents; p--) {
      const unsigned cid = constraint_refs[*(p - 1)];
      lrat_chain.push_back (cid);
    }
  }
  const int64_t new_id = ++clause_id;
  constraint_refs[id] = new_id;
  proof->add_constraint_clause (new_id, clause, lrat_chain, false);
  clause.clear ();
  lrat_chain.clear ();
}

void Internal::citten_trace_original_clause (unsigned id, size_t, int *) {
  assert (proof);
  // TODO: trace? original constraint clause already exists,
  // either as assumption clause or constraint

  assert (last_added_original);
  LOG ("trace original[%" PRId64 "] = %d", last_added_original, id);
  constraint_refs[id] = last_added_original;
  last_added_original = 0;
}

void Internal::init_constraint_cat () {
  assert (!constraint_cat);
  constraint_cat = citten_init ();
#ifdef LOGGING
  if (opts.log)
    citten_set_logging (constraint_cat);
#endif
  if (external->terminator)
    citten_set_terminator (constraint_cat, internal, cat_terminate);
  citten_track_antecedents (constraint_cat);
  citten_keep_assumptions (constraint_cat);
  citten_set_chronological (constraint_cat, opts.constraintchrono);
  citten_propagator propagator;
  propagator.state = this;
  propagator.cb_check_model = c_cb_check_model;
  propagator.cb_add_reason_clause_lit = c_cb_add_reason_clause_lit;
  propagator.cb_propagate = c_cb_propagate;
  propagator.notify_assignment = c_notify_assignment;
  propagator.notify_backtrack = c_notify_backtrack;
  propagator.notify_new_decision_level = c_notify_new_decision_level;
  citten_connect_propagator (constraint_cat, propagator);
  if (opts.constrainttrace && proof) {
    citten_tracer tracer;
    tracer.state = this;
    tracer.trace_add_derived_clause = c_trace_derived_clause;
    tracer.trace_add_original_clause = c_trace_original_clause;
    citten_connect_tracer (constraint_cat, tracer);
  }
  for (auto &other : assumptions) {
    LOG ("citten assume %s", LOGLIT (other));
    citten_assume_signed (constraint_cat, other);
  }
}

void Internal::constrain (int lit, int64_t ext_id) {
  if (unsat)
    return;
  if (level)
    backtrack_without_updating_phases (0);
  if (!constraint_cat)
    init_constraint_cat ();
  if (lit) {
    LOG ("adding %s to internal constraints", LOGLIT (lit));
    constraint_tmp.push_back (lit);
    return;
  }
  PROFILE_SCOPE (constraints);
  assert (!lit);
  stats.constraints_added++;
  LOG (constraint_tmp, "shrinking constraint");
  bool satisfied_constraint = false;
  bool derived_constraint = false; // !lrat_chain.empty ();
  const vector<int>::const_iterator end = constraint_tmp.end ();
  vector<int>::iterator i = constraint_tmp.begin ();
  // use analyzed for tracking units with lrat
  assert (analyzed.empty ());
  for (vector<int>::const_iterator j = i; j != end; j++) {
    const auto other = *j;
    int tmp = marked (other);
    if (tmp > 0) {
      derived_constraint = true;
      LOG ("removing duplicated literal %d from constraint", other);
    } else if (tmp < 0) {
      LOG ("tautological since both %d and %d occur in constraint", -other,
           lit);
      satisfied_constraint = true;
      break;
    } else {
      tmp = val (other);
      if (tmp < 0) {
        assert (clause.empty ());
        if (lrat) {
          mark (other);
          analyzed.push_back (other);
          int elit = externalize (other);
          unsigned eidx = (elit > 0) + 2u * (unsigned) abs (elit);
          // the external units are handled somewhere else
          if (!external->ext_units[eidx]) {
            lrat_chain.push_back (unit_id (-other));
          }
        }
        derived_constraint = true;
        LOG ("removing falsified literal %d from constraint clause", other);
      } else if (tmp > 0) {
        LOG ("satisfied constraint with literal %d", other);
        satisfied_constraint = true;
        break;
      } else {
        *i++ = other;
        mark (other);
      }
    }
  }
  constraint_tmp.resize (i - constraint_tmp.begin ());
  for (const auto &lit : constraint_tmp)
    unmark (lit);
  if (lrat)
    for (const auto &lit : analyzed)
      unmark (lit);
  analyzed.clear ();
  if (satisfied_constraint) {
    lrat_chain.clear ();
    constraint_tmp.clear ();
    stats.constraints_sat++;
    return;
  }
  int64_t int_id = ext_id;
  if (derived_constraint) {
    int_id = ++clause_id;
    if (proof) {
      if (lrat)
        lrat_chain.push_back (ext_id);
      proof->add_constraint_clause (int_id, constraint_tmp, lrat_chain,
                                    false);
      lrat_chain.clear ();
    }
  }
  // TODO: relies on int_id < INT_MAX. This is a hard limit for citten,
  // but mapping the ids again, before adding them to citten would get
  // rid of the dependence on the 'clause_id' counter and would allow
  // adding INT_MAX constraints per query (instead of INT_MAX - clause_id).
  assert (int_id < INT_MAX);
  constraint_ids[ext_id] = int_id;
  if (constraint_tmp.empty ()) {
    // constraints.push_back (0);
    unsat_constraint = true;
    constraint_fail[int_id] = 1;
    conclusion.push_back (ext_id);
    if (int_id != ext_id)
      conclusion.push_back (int_id);
    LOG (conclusion, "empty constraint conclusion");
    // unsat_constraint already contains the information...
    // marked_failed = false; // allow to trigger failing ()
  } else {
    for (const auto &lit : constraint_tmp) {
      // constraints.push_back (lit);
      stats.constraints_lit++;
      Flags &f = flags (lit);
      assert (flags (lit).status != Flags::UNUSED);
      if (!f.constrained) {
        constraint_vars.push_back (abs (lit));
        stats.constraints_vars++;
        f.constrained = true;
        freeze (lit);
        if (!f.assumed)
          constraints_without_assumptions++;
      }
    }
    stats.constraints_current++;
    last_added_original = int_id;
    citten_clause_with_id (constraint_cat, int_id, constraint_tmp.size (),
                           constraint_tmp.data ());
    if (opts.constraintphase == 2) {
      PROFILE_SCOPE (constraintsphase);
      for (auto &lit : constraint_tmp) {
        citten_phase_signed_literal (constraint_cat, lit);
      }
    }
    // constraints.push_back (0);
    constraint_tmp.clear ();
  }
}

void Internal::mark_failed_constraint (int64_t id) {
  stats.constraints_failed++;
  constraint_fail[id] = true;
  // TODO: external id?
  conclusion.push_back (id);
}

bool Internal::failed_constraint (int64_t id) {
  conclude_unsat ();
  if (unsat)
    return false;
  if (!unsat_constraint)
    return false;
  if (constraint_ids.find (id) == constraint_ids.end ())
    return false;
  // assert (constraint_vars.size () == constraint_fail.size ());
  const bool res = constraint_fail[constraint_ids[id]];
  LOG ("%s constraint[%" PRId64 "]", res ? "failing" : "not failing", id);
  return res;
}

void Internal::reset_constraint () {
  if (!constraint_cat)
    return;
  stats.constraints_reset++;
  for (auto lit : constraint_vars) {
    if (lit) {
      melt (lit);
      flags (lit).constrained = 0;
    }
  }
  LOG ("cleared %zd constraint literals", constraint_vars.size ());
  // constraints.clear ();
  constraint_vars.clear ();
  constraint_ids.clear ();
  constraint_fail.clear ();
  constraint_fixed.clear ();
  get_citten_statistics (constraint_cat);
  citten_release (constraint_cat);
  constraints_without_assumptions = 0;
  constraint_cat = 0;
  unsat_constraint = 0;
  unit_constraint_vars = false;
  marked_failed = true;
  last_constraint_idx = 0;
  size_implicant = 0;
  constraint_refs.clear ();

  // citten propagator state.
  citten_levels.clear ();
  citten_trail.clear ();
  citten_reverse_levels.clear ();
  assert (!failing_constraint_idx);
  last_shared_constraint = 0;
  citten_propagated = 0;
  constraint_conflict = 0;
  stats.constraints_current = 0;
  stats.constraints_comm = 0;
}

void Internal::analyze_failing_constraint (int failed, bool eager) {
  PROFILE_SCOPE (constraintsanalyze);
  stats.constraints_analyzed++;

  LOG ("analyzing failing constraint %s", LOGLIT (failed));

  assert (analyzed.empty ());
  assert (clause.empty ());
  assert (lrat_chain.empty ());
  // assert (!unsat);

  assert (val (failed) < 0);

  Var &w = var (failed);
  Flags &g = flags (failed);
  int efailed = externalize (failed);
  if (proof && g.fixed ()) {
    if (g.assumed) {
      for (auto &alit : external->assumptions) {
        if (external->internalize (alit) != failed)
          continue;
        efailed = alit;
        break;
      }
    } else {
      for (auto &alit : external->constraints) {
        if (external->internalize (alit) != failed)
          continue;
        efailed = alit;
        break;
      }
    }
  }
  assert (w.reason || !w.level);

  assert (clause.empty ());

  if (w.reason == external_reason) {
    w.reason = learn_external_reason_clause (-failed, 0, true);
    assert (w.reason || !w.level);
  }
  // unit.
  if (!w.level) {
    LOG ("root-level falsified constraint literal %d", failed);
    const int64_t id = ++clause_id;
    if (proof) {
      if (lrat) {
        unsigned eidx = (efailed > 0) + 2u * (unsigned) abs (efailed);
        assert ((size_t) eidx < external->ext_units.size ());
        int64_t uid = external->ext_units[eidx];
        if (!uid) {
          uid = unit_id (-failed);
        }
        lrat_chain.push_back (uid);
      }
      // assumption clauses do not use constraints
      proof->add_assumption_clause (id, -efailed, lrat_chain, true);
    }

    lrat_chain.clear ();

    stats.constraints_comm++;
    if (eager) {
      last_added_original = id;
      citten_unit_with_id_ignore_prime (constraint_cat, id, -failed);
    } else {
      clause.push_back (-failed);
    }
    return;
  }

  // Fall through to third case (3).
  LOG ("starting with constraint literal %s", LOGLIT (failed));

  // The 'trail' serves as working stack for a DFS through the
  // implication graph until decisions, which are all assumptions, or
  // units are reached.
  {
    LOG ("failed constraint literal %d", failed);
    assert (!g.seen);
    g.seen = true;
    analyzed.push_back (-failed);
    clause.push_back (-failed);
    // assert (citten_current_value (constraint_cat, failed) > 0);
    assert (w.reason);
    assert (w.reason != external_reason);
    for (const auto &other : *w.reason) {
      Flags &f = flags (other);
      if (f.seen)
        continue;
      f.seen = true;
      assert (val (other) < 0);
      analyzed.push_back (-other);
    }
    if (lrat)
      lrat_chain.push_back (w.reason->id);
  }

  {
    size_t next = var (failed).trail;
    while (next != 0) {
      const int lit = trail[--next];
      Flags &f = flags (lit);
      if (!f.seen)
        continue;
      assert (val (lit) > 0);
      Var &v = var (lit);
      if (!v.level) {
        if (lrat) {
          lrat_chain.push_back (unit_id (lit));
        }
        continue;
      }
      if (v.reason == external_reason) {
        v.reason = learn_external_reason_clause (lit, 0, true);
        if (!v.reason) {
          assert (!v.level);
          v.level = 0;
          if (lrat) {
            lrat_chain.push_back (unit_id (lit));
          }
          continue;
        }
      }
      assert (v.reason != external_reason);
      if (v.reason) {
        assert (v.level);
        LOG (v.reason, "analyze reason");
        for (const auto &other : *v.reason) {
          Flags &f = flags (other);
          if (f.seen)
            continue;
          f.seen = true;
          assert (val (other) < 0);
          analyzed.push_back (-other);
        }
        if (lrat)
          lrat_chain.push_back (v.reason->id);
      } else {
        assert (assumed (lit) || assumed (-lit) || constrained (lit));
        LOG ("failed assumption %d", lit);
        assert (citten_current_value (constraint_cat, lit) > 0);
        clause.push_back (-lit);
      }
    }
    clear_analyzed_literals ();

    // Doing clause minimization here does not do anything because
    // the clause already contains only one literal of each level
    // and minimization can never reduce the number of levels

    VERBOSE (1, "found %zd failed assumptions %.0f%%", clause.size (),
             percent (clause.size (), assumptions.size () +
                                          constraints_without_assumptions));

    // We do not actually need to learn this clause, since the conflict is
    // forced already by some other clauses.  There is also no bumping
    // of variables nor clauses necessary.  But we still want to check
    // correctness of the claim that the determined subset of failing
    // assumptions are a high-level core or equivalently their negations
    // form a unit-implied clause. Finally add the clause to citten.
    //
    const int64_t id = ++clause_id;
    if (proof) {
      std::reverse (lrat_chain.begin (), lrat_chain.end ());
      // not using constraints
      proof->add_assumption_clause (id, clause, lrat_chain, false);
    }
    // TODO: bump citten
    if (opts.constraintbump == 1 || opts.constraintphase) {
      PROFILE_SCOPE (constraintsphase);
      for (auto &lit : clause) {
        if (opts.constraintbump)
          citten_bump_signed_literal (constraint_cat, lit);
        if (opts.constraintphase)
          citten_phase_signed_literal (constraint_cat, lit);
      }
      PROFILE_SCOPE_EARLY_EXIT (constraintsphase);
    }
    lrat_chain.clear ();
    stats.constraints_comm++;
    if (eager) {
      last_added_original = id;
      if (clause.size () == 1)
        citten_unit_with_id_ignore_prime (constraint_cat, id,
                                          clause.back ());
      else
        citten_clause_with_id (constraint_cat, id, clause.size (),
                               clause.data ());
      clause.clear ();
    }
  }
}

} // namespace CaDiCaL
