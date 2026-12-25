//A click on a picture shows it large. Without scripts, the pictures are just not clickable.
(function () {
  var german = document.documentElement.lang === 'de';
  var texts = german ? {open: 'Bild vergrößern', close: 'Schließen', previous: 'Vorheriges Bild', next: 'Nächstes Bild'}
    : {open: 'Enlarge the picture', close: 'Close', previous: 'Previous picture', next: 'Next picture'};
  if (!window.HTMLDialogElement) return;

  //The comparison has its own use of the mouse
  var pictures = Array.from(document.querySelectorAll('main img')).filter(function (img) { return !img.closest('.compare'); });
  var current = 0, startX = null;

  var viewer = document.createElement('dialog');
  viewer.className = 'viewer';
  var large = document.createElement('img');
  var caption = document.createElement('p');
  function makeButton(name, sign, action) {
    var button = document.createElement('button');
    button.type = 'button';
    button.className = name;
    button.textContent = sign;
    button.setAttribute('aria-label', texts[name]);
    button.addEventListener('click', action);
    return button;
  }
  function show(number) {
    current = (number + pictures.length) % pictures.length;
    large.src = pictures[current].currentSrc || pictures[current].src;
    large.width = pictures[current].getAttribute('width');
    large.height = pictures[current].getAttribute('height');
    large.alt = caption.textContent = pictures[current].alt;
  }
  viewer.append(large, caption,
    makeButton('previous', '‹', function () { show(current - 1); }),
    makeButton('next', '›', function () { show(current + 1); }),
    makeButton('close', '×', function () { viewer.close(); }));
  document.body.append(viewer);

  pictures.forEach(function (img, number) {
    var button = document.createElement('button');
    button.type = 'button';
    button.className = 'zoom';
    button.title = texts.open;
    img.replaceWith(button);
    button.append(img);
    button.addEventListener('click', function () {
      show(number);
      viewer.showModal();
    });
  });

  //Everything except the arrows closes it; the Escape key does that anyway
  viewer.addEventListener('click', function (event) {
    if (event.target.tagName !== 'BUTTON' && viewer.open) viewer.close();
  });
  viewer.addEventListener('close', function () {
    pictures[current].parentNode.focus({preventScroll: true});
    pictures[current].scrollIntoView({block: 'nearest'});
  });
  viewer.addEventListener('keydown', function (event) {
    if (event.key === 'ArrowLeft') show(current - 1);
    if (event.key === 'ArrowRight') show(current + 1);
  });

  //Swiping on a phone
  viewer.addEventListener('touchstart', function (event) { startX = event.touches.length === 1 ? event.touches[0].clientX : null; }, {passive: true});
  viewer.addEventListener('touchend', function (event) {
    var distance = startX === null ? 0 : event.changedTouches[0].clientX - startX;
    if (Math.abs(distance) < 50) return;
    event.preventDefault(); //no click, which would close it
    show(current + (distance < 0 ? 1 : -1));
  });
})();
