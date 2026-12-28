import { Head, Link } from "@ilha/inertia";

const Missing = () => (
  <>
    <Head title="Not found" />
    <h1>There is no such page</h1>
    <Link href="/">All events</Link>
  </>
);

export default Missing;
