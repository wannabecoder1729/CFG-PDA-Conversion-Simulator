/* =============================================
   CFG → PDA Simulator — script.js
   Full engine: parser, converter, simulator, stack
   ============================================= */

"use strict";

/* ──────────────────────────────────────────────
   DATA STRUCTURES
   ────────────────────────────────────────────── */

/**
 * CFG  { nonTerminals: Set, terminals: Set,
 *         startSymbol: string, productions: [{left, right}] }
 *
 * PDA  { state: 'q', transitions: [Transition],
 *         initialStack: string }
 *
 * Transition { fromState, inputSym, stackTop,
 *               toState, pushSymbols }
 *
 * SimStep    { stepNum, state, remainingInput,
 *               stackSnapshot, ruleApplied, transitionIndex }
 */

/* ──────────────────────────────────────────────
   MODULE: CFG PARSER  (cfg_parser.c equivalent)
   ────────────────────────────────────────────── */

function parseCFG(rawText, startSym) {
  const lines = rawText
    .split('\n')
    .map(l => l.trim())
    .filter(l => l.length > 0);

  if (lines.length === 0) throw new Error("Grammar is empty. Please enter at least one production.");

  const productions = [];
  const nonTerminals = new Set();
  const terminals    = new Set();

  for (const line of lines) {
    const arrowIdx = line.indexOf('->');
    if (arrowIdx === -1) throw new Error(`Missing '->' in rule: "${line}"`);

    const lhs = line.slice(0, arrowIdx).trim();
    if (!lhs || lhs.length === 0) throw new Error(`Empty left-hand side in: "${line}"`);
    if (!/^[A-Z][A-Z0-9']*$/.test(lhs)) throw new Error(`Non-terminal must start with uppercase letter: "${lhs}"`);

    nonTerminals.add(lhs);
    const rhsParts = line.slice(arrowIdx + 2).split('|').map(p => p.trim());

    for (const rhs of rhsParts) {
      const right = (rhs === 'ε' || rhs === '' || rhs === 'eps') ? 'ε' : rhs;
      productions.push({ left: lhs, right });

      // Collect terminals from RHS
      for (const ch of right) {
        if (ch === 'ε') continue;
        if (/[a-z0-9]/.test(ch)) terminals.add(ch);
        else if (/[A-Z]/.test(ch)) nonTerminals.add(ch);
      }
    }
  }

  if (!nonTerminals.has(startSym)) {
    throw new Error(`Start symbol '${startSym}' not found in grammar non-terminals: {${[...nonTerminals].join(', ')}}`);
  }

  return { nonTerminals, terminals, startSymbol: startSym, productions };
}

/* ──────────────────────────────────────────────
   MODULE: PDA CONVERTER  (pda_converter.c)
   ────────────────────────────────────────────── */

/**
 * Standard CFG → PDA conversion (Sipser / Linz algorithm):
 *
 *  q_start → q (push start symbol):
 *    δ(q_start, ε, Z) → (q, S·Z)      [Z = bottom marker]
 *
 *  For each production A → α:
 *    δ(q, ε, A) → (q, α)
 *
 *  For each terminal a:
 *    δ(q, a, a) → (q, ε)              [match/pop]
 *
 *  Accept state:
 *    δ(q, ε, Z) → (q_accept, ε)       [Z popped = accepted]
 */
function convertCFGtoPDA(cfg) {
  const transitions = [];
  let tIdx = 0;

  // Push start symbol (we use bottom-of-stack marker '$')
  transitions.push({
    id: tIdx++,
    fromState:   'q_start',
    inputSym:    'ε',
    stackTop:    '$',
    toState:     'q',
    pushSymbols: cfg.startSymbol + '$',
    rule:        `INIT: push ${cfg.startSymbol}$ onto stack`
  });

  // Production rules → epsilon transitions
  for (const prod of cfg.productions) {
    const push = prod.right === 'ε' ? 'ε' : prod.right;
    transitions.push({
      id: tIdx++,
      fromState:   'q',
      inputSym:    'ε',
      stackTop:    prod.left,
      toState:     'q',
      pushSymbols: push,
      rule:        `${prod.left} → ${prod.right}`
    });
  }

  // Terminal scan transitions
  for (const t of cfg.terminals) {
    transitions.push({
      id: tIdx++,
      fromState:   'q',
      inputSym:    t,
      stackTop:    t,
      toState:     'q',
      pushSymbols: 'ε',
      rule:        `MATCH: consume '${t}', pop '${t}'`
    });
  }

  // Accept transition (empty stack + bottom marker)
  transitions.push({
    id: tIdx++,
    fromState:   'q',
    inputSym:    'ε',
    stackTop:    '$',
    toState:     'q_accept',
    pushSymbols: 'ε',
    rule:        'ACCEPT: input empty, stack empty'
  });

  return {
    states:       ['q_start', 'q', 'q_accept'],
    stackSymbols: [...cfg.nonTerminals, ...cfg.terminals, '$'],
    transitions,
    initialState: 'q_start',
    acceptState:  'q_accept',
    initialStack: '$'
  };
}

/* ──────────────────────────────────────────────
   MODULE: STACK  (stack.c equivalent)
   ────────────────────────────────────────────── */

class PDAStack {
  constructor() { this._data = []; }

  push(sym) { this._data.push(sym); }
  pop()      { return this._data.pop(); }
  peek()     { return this._data[this._data.length - 1]; }
  isEmpty()  { return this._data.length === 0; }
  size()     { return this._data.length; }

  // Returns array top-first (for display)
  snapshot() { return [...this._data].reverse(); }

  // Push a string of symbols left-to-right (so last char is new top)
  pushString(s) {
    if (s === 'ε' || s === '') return;
    for (let i = s.length - 1; i >= 0; i--) {
      this._data.push(s[i]);
    }
  }

  clone() {
    const c = new PDAStack();
    c._data = [...this._data];
    return c;
  }
}

/* ──────────────────────────────────────────────
   MODULE: SIMULATOR  (simulator.c equivalent)
   ────────────────────────────────────────────── */

/**
 * Simulate PDA on inputStr.
 * Returns { accepted: bool, steps: SimStep[], error: string|null }
 *
 * Uses BFS/DFS to handle nondeterminism (epsilon transitions).
 * We record a canonical accepting path if one exists.
 */
function simulatePDA(pda, inputStr) {
  const MAX_STEPS = 500;

  // Configuration: { state, inputPos, stack, history }
  const initial = {
    state:    'q_start',
    inputPos: 0,
    stack:    new PDAStack(),
    history:  []
  };
  initial.stack.push('$'); // bottom marker

  const queue = [initial];
  let  visited = new Set();
  let  stepCounter = 0;

  function configKey(cfg) {
    return `${cfg.state}|${cfg.inputPos}|${cfg.stack.snapshot().join('')}`;
  }

  while (queue.length > 0 && stepCounter < MAX_STEPS) {
    const config = queue.shift();
    stepCounter++;

    const key = configKey(config);
    if (visited.has(key)) continue;
    visited.add(key);

    const { state, inputPos, stack } = config;
    const remaining = inputStr.slice(inputPos);
    const stackTop  = stack.peek();

    // Check acceptance
    if (state === 'q_accept' && inputPos === inputStr.length) {
      // Build final step
      const finalSteps = [...config.history, {
        stepNum:        config.history.length + 1,
        state,
        remainingInput: '',
        stackSnapshot:  stack.snapshot(),
        ruleApplied:    'ACCEPT: input consumed, stack empty'
      }];
      return { accepted: true, steps: finalSteps, error: null };
    }

    // Try all applicable transitions
    for (const tr of pda.transitions) {
      if (tr.fromState !== state) continue;

      const inputMatch = tr.inputSym === 'ε' || (inputPos < inputStr.length && inputStr[inputPos] === tr.inputSym);
      const stackMatch = stackTop !== undefined && stackTop === tr.stackTop;

      if (!inputMatch || !stackMatch) continue;

      // Apply transition
      const newStack = stack.clone();
      newStack.pop(); // pop stackTop

      if (tr.pushSymbols !== 'ε' && tr.pushSymbols !== '') {
        newStack.pushString(tr.pushSymbols);
      }

      const newInputPos = tr.inputSym === 'ε' ? inputPos : inputPos + 1;
      const newState    = tr.toState;

      const stepRecord = {
        stepNum:        config.history.length + 1,
        state:          state,
        remainingInput: remaining,
        stackSnapshot:  stack.snapshot(),
        ruleApplied:    tr.rule,
        transitionId:   tr.id,
        nextState:      newState
      };

      queue.push({
        state:    newState,
        inputPos: newInputPos,
        stack:    newStack,
        history:  [...config.history, stepRecord]
      });
    }
  }

  // Build a rejection trace (walk as far as possible for display)
  const rejectTrace = buildRejectionTrace(pda, inputStr);
  return { accepted: false, steps: rejectTrace, error: null };
}

function buildRejectionTrace(pda, inputStr) {
  const steps  = [];
  let state    = 'q_start';
  let inputPos = 0;
  const stack  = new PDAStack();
  stack.push('$');

  const MAX = 40;
  let iter = 0;

  function applyFirst() {
    const stackTop  = stack.peek();
    const remaining = inputStr.slice(inputPos);

    for (const tr of pda.transitions) {
      if (tr.fromState !== state) continue;
      const iM = tr.inputSym === 'ε' || (inputPos < inputStr.length && inputStr[inputPos] === tr.inputSym);
      const sM = stackTop !== undefined && stackTop === tr.stackTop;
      if (!iM || !sM) continue;

      steps.push({
        stepNum:        steps.length + 1,
        state,
        remainingInput: remaining,
        stackSnapshot:  stack.snapshot(),
        ruleApplied:    tr.rule,
        transitionId:   tr.id
      });

      stack.pop();
      if (tr.pushSymbols !== 'ε') stack.pushString(tr.pushSymbols);
      if (tr.inputSym !== 'ε') inputPos++;
      state = tr.toState;
      return true;
    }
    return false;
  }

  while (iter < MAX && applyFirst()) iter++;

  steps.push({
    stepNum:        steps.length + 1,
    state,
    remainingInput: inputStr.slice(inputPos),
    stackSnapshot:  stack.snapshot(),
    ruleApplied:    'NO VALID TRANSITION → REJECT'
  });

  return steps;
}

/* ──────────────────────────────────────────────
   GLOBAL STATE
   ────────────────────────────────────────────── */

let g_cfg         = null;
let g_pda         = null;
let g_simResult   = null;
let g_stepIndex   = -1;   // current step being displayed (-1 = not started)

/* ──────────────────────────────────────────────
   UI: CONVERT
   ────────────────────────────────────────────── */

function handleConvert() {
  clearError();
  clearStatus();
  resetSimDisplay();

  const raw   = document.getElementById('grammarInput').value;
  const start = document.getElementById('startSymbol').value.trim();

  try {
    g_cfg = parseCFG(raw, start);
    g_pda = convertCFGtoPDA(g_cfg);
    renderTransitionTable(g_pda.transitions);
    g_simResult = null;
    g_stepIndex = -1;
    enableButton('btnSimulate', true);
    enableButton('btnPrev',     false);
    enableButton('btnNext',     false);
    enableButton('btnReset',    false);
  } catch (e) {
    showError(e.message);
  }
}

/* ──────────────────────────────────────────────
   UI: SIMULATE
   ────────────────────────────────────────────── */

function handleSimulate() {
  clearError();
  clearStatus();
  resetSimDisplay();

  if (!g_pda) { showError("Please convert a grammar first."); return; }

  const input = document.getElementById('inputString').value.trim();
  // allow empty string
  try {
    g_simResult = simulatePDA(g_pda, input);
    g_stepIndex = 0;

    renderAllSteps(g_simResult.steps);
    activateStep(g_stepIndex);
    updateProgress();
    enableButton('btnPrev',  false);
    enableButton('btnNext',  g_simResult.steps.length > 1);
    enableButton('btnReset', true);

    if (g_stepIndex === g_simResult.steps.length - 1) {
      showFinalStatus();
    }
  } catch (e) {
    showError(e.message);
  }
}

function handleNext() {
  if (!g_simResult) return;
  if (g_stepIndex < g_simResult.steps.length - 1) {
    g_stepIndex++;
    activateStep(g_stepIndex);
    updateProgress();
    enableButton('btnPrev', true);
    enableButton('btnNext', g_stepIndex < g_simResult.steps.length - 1);
    if (g_stepIndex === g_simResult.steps.length - 1) showFinalStatus();
  }
}

function handlePrev() {
  if (!g_simResult) return;
  if (g_stepIndex > 0) {
    g_stepIndex--;
    clearStatus();
    activateStep(g_stepIndex);
    updateProgress();
    enableButton('btnNext', true);
    enableButton('btnPrev', g_stepIndex > 0);
  }
}

function handleReset() {
  g_simResult = null;
  g_stepIndex = -1;
  resetSimDisplay();
  clearStatus();
  clearError();
  enableButton('btnPrev',     false);
  enableButton('btnNext',     false);
  enableButton('btnReset',    false);
  enableButton('btnSimulate', true);
  document.getElementById('progressWrap').style.display = 'none';
}

/* ──────────────────────────────────────────────
   RENDER: TRANSITION TABLE
   ────────────────────────────────────────────── */

function renderTransitionTable(transitions) {
  const container = document.getElementById('tableContainer');
  if (!transitions || transitions.length === 0) {
    container.innerHTML = `<div class="table-placeholder"><p>No transitions generated.</p></div>`;
    return;
  }

  let html = `
    <table class="pda-table">
      <thead>
        <tr>
          <th>#</th>
          <th>From State</th>
          <th>Input</th>
          <th>Stack Top</th>
          <th>To State</th>
          <th>Push</th>
        </tr>
      </thead>
      <tbody>
  `;

  for (const tr of transitions) {
    const iEps = tr.inputSym  === 'ε';
    const pEps = tr.pushSymbols === 'ε';
    html += `
      <tr id="tr-row-${tr.id}">
        <td class="cell-state">${tr.id}</td>
        <td class="cell-state">${tr.fromState}</td>
        <td class="${iEps ? 'cell-eps' : 'cell-sym'}">${tr.inputSym}</td>
        <td class="cell-sym">${tr.stackTop}</td>
        <td class="cell-state">${tr.toState}</td>
        <td class="${pEps ? 'cell-eps' : 'cell-push'}">${tr.pushSymbols}</td>
      </tr>
    `;
  }

  html += `</tbody></table>`;
  container.innerHTML = html;
}

function highlightTransitionRow(trId) {
  document.querySelectorAll('.pda-table tbody tr').forEach(r => r.classList.remove('highlight-row'));
  if (trId !== undefined && trId !== null) {
    const row = document.getElementById(`tr-row-${trId}`);
    if (row) {
      row.classList.add('highlight-row');
      row.scrollIntoView({ block: 'nearest', behavior: 'smooth' });
    }
  }
}

/* ──────────────────────────────────────────────
   RENDER: SIMULATION STEPS
   ────────────────────────────────────────────── */

function renderAllSteps(steps) {
  const container = document.getElementById('stepsContainer');
  let html = '';

  for (const s of steps) {
    const stackStr = s.stackSnapshot.length ? s.stackSnapshot.join(' | ') : '(empty)';
    html += `
      <div class="step-card" id="step-card-${s.stepNum}">
        <div class="step-num">S${String(s.stepNum).padStart(2,'0')}</div>
        <div class="step-body">
          <div class="step-rule">▸ ${escHtml(s.ruleApplied)}</div>
          <div class="step-input">Input left: <span style="color:var(--teal)">${escHtml(s.remainingInput) || '(none)'}</span></div>
          <div class="step-stack-snap">Stack: ${escHtml(stackStr)}</div>
        </div>
      </div>
    `;
  }

  container.innerHTML = html;
}

function activateStep(idx) {
  const steps = g_simResult.steps;
  const step  = steps[idx];

  // Highlight step card
  document.querySelectorAll('.step-card').forEach(c => c.classList.remove('active-step'));
  const card = document.getElementById(`step-card-${step.stepNum}`);
  if (card) {
    card.classList.add('active-step');
    card.scrollIntoView({ block: 'nearest', behavior: 'smooth' });
  }

  // Update right panel info
  document.getElementById('stepInfoCard').style.display = 'block';
  document.getElementById('sivState').textContent  = step.state;
  document.getElementById('sivInput').textContent  = step.remainingInput || '(consumed)';
  document.getElementById('sivRule').textContent   = step.ruleApplied;

  // Highlight transition row
  highlightTransitionRow(step.transitionId);

  // Render stack
  renderStack(step.stackSnapshot);
}

/* ──────────────────────────────────────────────
   RENDER: STACK VISUALIZATION
   ────────────────────────────────────────────── */

function renderStack(snapshot) {
  const viz = document.getElementById('stackViz');

  if (!snapshot || snapshot.length === 0) {
    viz.innerHTML = `<div class="stack-empty-msg">Stack empty</div>`;
    return;
  }

  let html = '';
  for (let i = 0; i < snapshot.length; i++) {
    const sym  = snapshot[i];
    const isTop = i === 0;
    const isTerm = g_cfg && g_cfg.terminals.has(sym);
    const cls = isTop ? 'stack-cell top-cell'
              : isTerm ? 'stack-cell terminal-cell'
              : 'stack-cell';
    html += `<div class="${cls}">${escHtml(sym)}</div>`;
  }

  viz.innerHTML = html;
}

/* ──────────────────────────────────────────────
   PROGRESS & STATUS
   ────────────────────────────────────────────── */

function updateProgress() {
  const total   = g_simResult ? g_simResult.steps.length : 0;
  const current = g_stepIndex + 1;
  const pct     = total ? Math.round((current / total) * 100) : 0;

  document.getElementById('progressWrap').style.display = 'block';
  document.getElementById('progressText').textContent   = `Step ${current} / ${total}`;
  document.getElementById('progressBar').style.width    = pct + '%';
}

function showFinalStatus() {
  if (!g_simResult) return;
  const box = document.getElementById('statusBox');
  box.style.display = 'block';
  if (g_simResult.accepted) {
    box.className = 'status-box status-accept';
    box.innerHTML = '✓ &nbsp; STRING ACCEPTED';
  } else {
    box.className = 'status-box status-reject';
    box.innerHTML = '✗ &nbsp; STRING REJECTED';
  }
}

/* ──────────────────────────────────────────────
   HELPERS
   ────────────────────────────────────────────── */

function clearError()  { const b = document.getElementById('errorBox'); b.style.display='none'; b.textContent=''; }
function clearStatus() { const b = document.getElementById('statusBox'); b.style.display='none'; }
function showError(msg){ const b = document.getElementById('errorBox'); b.style.display='block'; b.textContent='⚠ ' + msg; }
function enableButton(id, on) { document.getElementById(id).disabled = !on; }

function resetSimDisplay() {
  document.getElementById('stepsContainer').innerHTML =
    `<div class="table-placeholder"><p>Simulation steps will appear here after you run the simulator.</p></div>`;
  document.getElementById('stackViz').innerHTML = `<div class="stack-empty-msg">Stack empty</div>`;
  document.getElementById('stepInfoCard').style.display = 'none';
  document.querySelectorAll('.step-card').forEach(c => c.classList.remove('active-step'));
  document.querySelectorAll('.pda-table tbody tr').forEach(r => r.classList.remove('highlight-row'));
}

function escHtml(str) {
  if (!str && str !== '') return '';
  return String(str)
    .replace(/&/g,'&amp;')
    .replace(/</g,'&lt;')
    .replace(/>/g,'&gt;');
}

/* ──────────────────────────────────────────────
   KEYBOARD SHORTCUTS
   ────────────────────────────────────────────── */
document.addEventListener('keydown', e => {
  if (e.target.tagName === 'TEXTAREA' || e.target.tagName === 'INPUT') return;
  if (e.key === 'ArrowRight') handleNext();
  if (e.key === 'ArrowLeft')  handlePrev();
});

/* ──────────────────────────────────────────────
   INIT: load sample grammar
   ────────────────────────────────────────────── */
window.addEventListener('DOMContentLoaded', () => {
  document.getElementById('grammarInput').value =
    "S -> 0BB\nB -> 0S | 1S | 0";
  document.getElementById('startSymbol').value  = "S";
  document.getElementById('inputString').value  = "010100";
});
