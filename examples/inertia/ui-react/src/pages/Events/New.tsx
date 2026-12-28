import { Head, useForm } from "@inertiajs/react";

const New = () => {
  const form = useForm({ place: "", title: "" });
  return (
    <>
      <Head title="New" />
      <h1>New event</h1>
      <form
        onSubmit={(event) => {
          event.preventDefault();
          form.post("/events");
        }}
      >
        <label>
          Title
          <input
            name="title"
            value={form.data.title}
            onChange={(event) => form.setData("title", event.currentTarget.value)}
          />
        </label>
        {form.errors.title ? <p className="error">{form.errors.title}</p> : null}
        <label>
          Place
          <input
            name="place"
            value={form.data.place}
            onChange={(event) => form.setData("place", event.currentTarget.value)}
          />
        </label>
        {form.errors.place ? <p className="error">{form.errors.place}</p> : null}
        <button type="submit" disabled={form.processing}>
          Create
        </button>
      </form>
    </>
  );
};

export default New;
