interface Props {
  message: string | null
}

/** Shows nothing if there is no error. */
export default function ErrorMessage({ message }: Props) {
  return message ? (
    <p className="error-message" role="alert">
      {message}
    </p>
  ) : null
}
