// Prefixes root-relative links (e.g. /language/types/) with the site's `base`
// so they keep working when the docs are served from a sub-path like /garud.
// Astro does not do this for links written in Markdown/MDX.
export default function rehypeBaseLinks({ base = '/' } = {}) {
  const prefix = base.replace(/\/+$/, '');
  const fix = (url) =>
    typeof url === 'string' &&
    url.startsWith('/') &&
    !url.startsWith('//') &&
    prefix &&
    url !== prefix &&
    !url.startsWith(prefix + '/')
      ? prefix + url
      : url;

  const visit = (node, fn) => {
    fn(node);
    if (Array.isArray(node.children)) for (const child of node.children) visit(child, fn);
  };

  return (tree) => {
    visit(tree, (node) => {
      if (node.type === 'element' && node.tagName === 'a' && node.properties?.href) {
        node.properties.href = fix(node.properties.href);
      }
      // JSX components in MDX, e.g. <LinkCard href="/..." />
      if (
        (node.type === 'mdxJsxFlowElement' || node.type === 'mdxJsxTextElement') &&
        Array.isArray(node.attributes)
      ) {
        for (const attr of node.attributes) {
          if (attr.type === 'mdxJsxAttribute' && attr.name === 'href') {
            attr.value = fix(attr.value);
          }
        }
      }
    });
  };
}
