import { useEffect, useState, useRef } from 'react';
import './App.css';

const API = 'http://localhost:8080';

// ===== Types =====
type ElementType = { key: number; vertex: number };

type TreeNode = {
  rank: number;
  item: { common_key: number; elements: ElementType[] } | null;
  left: TreeNode | null;
  right: TreeNode | null;
};

type HeadType = {
  rank: number;
  index: number;
  suffix_min_key: number | null;
  root: TreeNode | null;
};

type HeapData = {
  name: string;
  r: number;
  size: number;
  heads: HeadType[];
};

type LogEntry = {
  time: string;
  heap: string;
  action: string;
  detail: string;
};

type FullState = {
  heap1: HeapData;
  heap2: HeapData;
  epsilon: number;
  log: LogEntry[];
  last_extracted?: ElementType;
};

// ===== Tree Renderer =====
function RenderTree({ node, keyPrefix }: { node: TreeNode | null; keyPrefix: string }) {
  if (!node) return null;
  const ck = node.item?.common_key ?? 0;

  return (
    <div className="tree-node" key={keyPrefix}>
      <div className="rank-badge">r={node.rank}</div>
      {node.item ? (
        <>
          <div className="common-key">
            CK: {ck > 1000000 ? '∞' : ck}
          </div>
          <div className="elements-list">
            {node.item.elements.map((el, i) => {
              const isCorrupted = el.key !== ck;
              const isClean = el.key === ck;
              return (
                <span
                  key={i}
                  className={`element-badge ${isCorrupted ? 'corrupted' : ''} ${isClean ? 'clean' : ''}`}
                  title={isCorrupted ? `Original key ${el.key} corrupted to ${ck}` : 'Key matches common_key'}
                >
                  K:{el.key} V:{el.vertex}
                  {isCorrupted && ' ⚡'}
                </span>
              );
            })}
          </div>
        </>
      ) : (
        <div style={{ color: 'rgba(255,255,255,0.3)', fontSize: '0.8rem' }}>∅</div>
      )}

      {(node.left || node.right) && (
        <div className="tree-children">
          {node.left && <RenderTree node={node.left} keyPrefix={keyPrefix + '-L'} />}
          {node.right && <RenderTree node={node.right} keyPrefix={keyPrefix + '-R'} />}
        </div>
      )}
    </div>
  );
}

// ===== Heap Visualizer Panel =====
function HeapPanel({ heap, className }: { heap: HeapData; className: string }) {
  return (
    <div className={`heap-viz ${className}`}>
      <div className="heap-label">
        <span className="dot"></span>
        {heap.name} — {heap.size} elements, r={heap.r}
      </div>
      <div className="visualizer-area">
        {heap.heads.length === 0 ? (
          <div className="empty-msg">Empty — insert elements to visualize</div>
        ) : (
          heap.heads.map((head, i) => {
            const isSuffixMin = head.suffix_min_key === (head.root?.item?.common_key ?? null);
            return (
              <div key={i} className="head-container">
                <div className={`head-node ${isSuffixMin ? 'suffix-min' : ''}`}>
                  <div style={{ fontWeight: 700 }}>Head R:{head.rank}</div>
                  {isSuffixMin && (
                    <div style={{ fontSize: '0.75rem', color: '#34d399', fontWeight: 600 }}>
                      ⭐ Suffix Min
                    </div>
                  )}
                </div>
                <div className="head-link"></div>
                <RenderTree node={head.root} keyPrefix={`h${i}`} />
              </div>
            );
          })
        )}
      </div>
    </div>
  );
}

// ===== Main App =====
function App() {
  const [state, setState] = useState<FullState | null>(null);
  const [loading, setLoading] = useState(false);
  const [connected, setConnected] = useState<boolean | null>(null);

  // Custom insert inputs
  const [key1, setKey1] = useState('');
  const [vtx1, setVtx1] = useState('');
  const [key2, setKey2] = useState('');
  const [vtx2, setVtx2] = useState('');

  const logRef = useRef<HTMLDivElement>(null);

  const fetchState = async () => {
    try {
      const res = await fetch(`${API}/api/state`);
      const data = await res.json();
      setState(data);
      setConnected(true);
    } catch {
      setConnected(false);
    }
  };

  useEffect(() => { fetchState(); }, []);

  const doInsert = async (heapId: number, customKey?: number, customVertex?: number) => {
    setLoading(true);
    const key = customKey ?? Math.floor(Math.random() * 100);
    const vertex = customVertex ?? Math.floor(Math.random() * 1000);
    try {
      const res = await fetch(`${API}/api/insert`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ key, vertex, heap: heapId })
      });
      if (res.ok) setState(await res.json());
    } catch (e) { console.error(e); }
    setLoading(false);
  };

  const doExtract = async (heapId: number) => {
    setLoading(true);
    try {
      const res = await fetch(`${API}/api/extract`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ heap: heapId })
      });
      if (res.ok) setState(await res.json());
      else alert('Heap is empty!');
    } catch (e) { console.error(e); }
    setLoading(false);
  };

  const doMerge = async () => {
    setLoading(true);
    try {
      const res = await fetch(`${API}/api/merge`, { method: 'POST' });
      if (res.ok) setState(await res.json());
      else alert('Secondary heap is empty!');
    } catch (e) { console.error(e); }
    setLoading(false);
  };

  const doReset = async () => {
    setLoading(true);
    try {
      const res = await fetch(`${API}/api/reset`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ epsilon: state?.epsilon ?? 0.5 })
      });
      if (res.ok) setState(await res.json());
    } catch (e) { console.error(e); }
    setLoading(false);
  };

  const handleInsert1 = () => {
    if (key1.trim() && vtx1.trim()) {
      doInsert(1, parseInt(key1), parseInt(vtx1));
      setKey1(''); setVtx1('');
    } else {
      doInsert(1);
    }
  };

  const handleInsert2 = () => {
    if (key2.trim() && vtx2.trim()) {
      doInsert(2, parseInt(key2), parseInt(vtx2));
      setKey2(''); setVtx2('');
    } else {
      doInsert(2);
    }
  };

  const dis = loading || !connected;

  return (
    <div className="app-container">
      {/* Header */}
      <header className="header">
        <h1>Soft Heap Native Engine</h1>
        <p>Real-time visualization powered by your local C++ binary</p>

        {state && (
          <div className="stats-bar">
            <div className="stat-chip">ε = <span>{state.epsilon}</span></div>
            <div className="stat-chip">Heap₁ size: <span>{state.heap1.size}</span></div>
            <div className="stat-chip">Heap₂ size: <span>{state.heap2.size}</span></div>
            <div className="stat-chip">r = <span>{state.heap1.r}</span></div>
          </div>
        )}

        {connected === false && (
          <div className="connection-error">
            <strong>⚠ Connection Failed:</strong> Ensure <code>soft_heap_viz_server.exe</code> is running on port 8080.
          </div>
        )}

        {state?.last_extracted && (
          <div className="extracted-banner">
            ✓ Extracted Min → Key: {state.last_extracted.key}, Vertex: {state.last_extracted.vertex}
          </div>
        )}
      </header>

      {/* Controls */}
      <div className="controls-section">
        {/* Heap 1 controls */}
        <div className="control-panel heap1-panel">
          <h3>Primary Heap</h3>
          <div className="input-row">
            <label>Key</label>
            <input type="number" value={key1} onChange={e => setKey1(e.target.value)} placeholder="random" />
            <label>Vtx</label>
            <input type="number" value={vtx1} onChange={e => setVtx1(e.target.value)} placeholder="random" />
          </div>
          <div className="btn-row">
            <button className="btn-insert-1" onClick={handleInsert1} disabled={dis}>Insert</button>
            <button className="btn-random" onClick={() => doInsert(1)} disabled={dis}>Random</button>
            <button className="btn-extract" onClick={() => doExtract(1)} disabled={dis || state?.heap1.size === 0}>
              Extract Min
            </button>
          </div>
        </div>

        {/* Heap 2 controls */}
        <div className="control-panel heap2-panel">
          <h3>Secondary Heap</h3>
          <div className="input-row">
            <label>Key</label>
            <input type="number" value={key2} onChange={e => setKey2(e.target.value)} placeholder="random" />
            <label>Vtx</label>
            <input type="number" value={vtx2} onChange={e => setVtx2(e.target.value)} placeholder="random" />
          </div>
          <div className="btn-row">
            <button className="btn-insert-2" onClick={handleInsert2} disabled={dis}>Insert</button>
            <button className="btn-random" onClick={() => doInsert(2)} disabled={dis}>Random</button>
            <button className="btn-extract" onClick={() => doExtract(2)} disabled={dis || state?.heap2.size === 0}>
              Extract Min
            </button>
          </div>
        </div>

        {/* System controls */}
        <div className="control-panel system-panel">
          <h3>System</h3>
          <div className="btn-row">
            <button className="btn-merge" onClick={doMerge} disabled={dis || state?.heap2.size === 0}>
              ⟵ Merge H₂ → H₁
            </button>
            <button className="btn-reset" onClick={doReset} disabled={loading}>
              ↺ Reset All
            </button>
          </div>
        </div>
      </div>

      {/* Main: Heaps + Log */}
      <div className="main-layout">
        <div className="heaps-column">
          {state && <HeapPanel heap={state.heap1} className="heap1-viz" />}
          {state && <HeapPanel heap={state.heap2} className="heap2-viz" />}
        </div>

        <div className="log-column">
          <div className="log-panel">
            <h3>Operation Log</h3>
            <div className="log-entries" ref={logRef}>
              {(state?.log ?? []).map((entry, i) => (
                <div key={i} className={`log-entry action-${entry.action}`}>
                  <span className="log-time">{entry.time}</span>
                  <span className={`log-heap ${entry.heap}`}>[{entry.heap}]</span>
                  {entry.detail}
                </div>
              ))}
            </div>
          </div>
        </div>
      </div>
    </div>
  );
}

export default App;
