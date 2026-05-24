import { BrowserRouter as Router, Routes, Route } from 'react-router-dom';
import Home from '@/pages/Home';
import Excavate from '@/pages/Excavate';

export default function App() {
  return (
    <Router>
      <Routes>
        <Route path="/" element={<Home />} />
        <Route path="/excavate" element={<Excavate />} />
      </Routes>
    </Router>
  );
}
