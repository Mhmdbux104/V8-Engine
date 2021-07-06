<script lang="ts">
  import Dropzone from "svelte-file-dropzone";
  import Profile from "./Profile.svelte";

  let file : (File|null) = null;

  function handleFilesSelect(e) {
    const { acceptedFiles, fileRejections } = e.detail;
    file = acceptedFiles[0];
  }
</script>

<main>
  {#if file === null}
    <Dropzone on:drop={handleFilesSelect} />
  {:else}
    <Profile file={file} />
  {/if}
</main>

<style>
  :root {
    font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Oxygen,
      Ubuntu, Cantarell, 'Open Sans', 'Helvetica Neue', sans-serif;
  }
</style>
