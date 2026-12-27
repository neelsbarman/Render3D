import { Link, Route, Routes } from 'react-router-dom'
import MainLayout from './layouts/MainLayout'
import BenchmarkComparison from './pages/BenchmarkComparison/BenchmarkComparison'
import Dashboard from './pages/Dashboard/Dashboard'
import TestConfiguration from './pages/TestConfiguration/TestConfiguration'
import TestDetails from './pages/TestDetails/TestDetails'
import TestRuns from './pages/TestRuns/TestRuns'

export default function App() {
  return (
    <Routes>
      <Route element={<MainLayout />}>
        <Route index element={<Dashboard />} />
        <Route path="new-test" element={<TestConfiguration />} />
        <Route path="test-runs" element={<TestRuns />} />
        <Route path="test-runs/:id" element={<TestDetails />} />
        <Route path="benchmarks" element={<BenchmarkComparison />} />
        <Route path="*" element={<NotFound />} />
      </Route>
    </Routes>
  )
}

function NotFound() {
  return (
    <>
      <h1>Page not found</h1>
      <p>
        <Link to="/">Go to the overview</Link>
      </p>
    </>
  )
}
