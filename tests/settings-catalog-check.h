#pragma once

static void checkSettingsCatalogPolicy() {
    BackendClient client;
    CatalogController catalog(&client);
    QVERIFY(catalog.setProperty("hideNsfw",false));
    QVERIFY(!catalog.queryState().value("hideNsfw").toBool());
    catalog.updateQuery({{"nsfwOnly",true}});
    QVERIFY(catalog.queryState().value("nsfwOnly").toBool());
    catalog.updateQuery({{"kind","collections"}});
    catalog.openCollection("123");
    QVERIFY(catalog.setProperty("hideNsfw",true));
    catalog.back();
    QVERIFY(catalog.queryState().value("hideNsfw").toBool());
    QVERIFY(!catalog.queryState().value("nsfwOnly").toBool());
    catalog.author("123");
    catalog.back();
    QVERIFY(catalog.queryState().value("hideNsfw").toBool());
    catalog.updateQuery({{"hideNsfw",false},{"search","test"}});
    QVERIFY(catalog.queryState().value("hideNsfw").toBool());
}

static void checkSettingsCatalogResetGate(const QString &helper) {
    BackendClient client;
    CatalogController catalog(&client);
    QCOMPARE(catalog.property("canClearCache").toBool(),false);
    QVERIFY(!catalog.property("clearCacheReason").toString().isEmpty());
    catalog.clearCacheAndResync();
    QVERIFY(!catalog.errorSummary().isEmpty());
    QTemporaryDir directory;
    const auto root=directory.filePath("library");
    QProcess initialize;initialize.start(helper,{});QVERIFY(initialize.waitForStarted());
    initialize.write(QJsonDocument(QJsonObject{{"jsonrpc","2.0"},{"id",1},{"method","native.library.initialize"},{"params",QJsonObject{{"version",1},{"dataDir",root},{"operationId",QString(32,'a')},{"expectedRevision","0"}}}}).toJson(QJsonDocument::Compact)+'\n');
    initialize.closeWriteChannel();QVERIFY(initialize.waitForFinished());
    client.start(helper,{},root,true);
    QTRY_VERIFY_WITH_TIMEOUT(catalog.available(),5000);
    const SubmissionKey submission{"mod","123"};
    catalog.requestLibraryMedia("reset-gate",submission,false);
    QElapsedTimer gateWait;gateWait.start();
    while(!catalog.property("canClearCache").toBool() && gateWait.elapsed()<5000){
        if(catalog.libraryMediaSession().isEmpty())catalog.requestLibraryMedia("reset-gate",submission,false);
        waitEvents(1);
    }
    QVERIFY2(catalog.property("canClearCache").toBool(),qPrintable(catalog.clearCacheReason()+"; "+catalog.status()+"; "+catalog.errorSummary()));
    QVERIFY(!catalog.contentReady());
    QVERIFY(catalog.property("clearCacheReason").toString().isEmpty());
    client.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!catalog.property("canClearCache").toBool(),5000);
    QVERIFY(!catalog.property("clearCacheReason").toString().isEmpty());
}

// "More by author" lists every type, which the type control cannot show. Clearing the author must not leave that state.
static void checkAuthorClearRestoresListing() {
    BackendClient client;
    CatalogController catalog(&client);
    // From Sounds, with works in progress off.
    catalog.updateQuery({{"kind","sound"}});
    QCOMPARE(catalog.queryState().value("kind").toString(), QString("sound"));
    catalog.author("123");
    QCOMPARE(catalog.queryState().value("kind").toString(), QString());
    QVERIFY(catalog.queryState().value("includeWips").toBool());
    catalog.updateQuery({{"authorRemoteId",""}});
    QCOMPARE(catalog.queryState().value("kind").toString(), QString("sound"));
    QVERIFY(!catalog.queryState().value("includeWips").toBool());
    QVERIFY(catalog.queryState().value("authorRemoteId").toString().isEmpty());
    // From Mods with works in progress already on: that state comes back too.
    catalog.updateQuery({{"kind","mod"},{"includeWips",true}});
    catalog.author("456");
    catalog.updateQuery({{"authorRemoteId",""}});
    QCOMPARE(catalog.queryState().value("kind").toString(), QString("mod"));
    QVERIFY(catalog.queryState().value("includeWips").toBool());
    // A type the player picks while the author filter is on is kept.
    catalog.updateQuery({{"kind","sound"},{"includeWips",false}});
    catalog.author("789");
    catalog.updateQuery({{"kind","mod"}});
    catalog.updateQuery({{"authorRemoteId",""}});
    QCOMPARE(catalog.queryState().value("kind").toString(), QString("mod"));
    QVERIFY2(!catalog.queryState().value("includeWips").toBool(), "works in progress stayed on after clearing the author");
    // From the default listing, clearing returns to Mods without works in progress.
    CatalogController fresh(&client);
    fresh.author("123");
    fresh.updateQuery({{"authorRemoteId",""}});
    QCOMPARE(fresh.queryState().value("kind").toString(), QString("mod"));
    QVERIFY(!fresh.queryState().value("includeWips").toBool());
}

// Back leaves Browse only from a mod page opened in the Library, and picking a destination from the rail ends that trip.
static void checkBackFromLibraryTrip() {
    BackendClient client;
    CatalogController catalog(&client);
    const QVariantMap page{{"provider","gamebanana"},{"submissionType","mod"},{"submissionId","42"}};
    int returned = 0;
    QObject::connect(&catalog, &CatalogController::returnToLibrary, [&] { ++returned; });
    // The top Browse listing has no Back.
    QVERIFY(!catalog.canBack());
    QVERIFY(catalog.backTarget().isEmpty());
    // A mod page opened from the Library: Back names the Library and leaves for it.
    catalog.openSubmission(page, true);
    QVERIFY(catalog.canBack());
    QCOMPARE(catalog.backTarget(), QString("library"));
    catalog.back();
    QCOMPARE(returned, 1);
    // Picking Browse in the rail instead ends the trip: the listing shows no Back and Back does not leave Browse.
    catalog.openSubmission(page, true);
    catalog.clearLibraryReturn();
    catalog.browse();
    QVERIFY2(!catalog.canBack(), "Back stayed on the top Browse listing after a rail pick");
    QVERIFY(catalog.backTarget().isEmpty());
    catalog.back();
    QCOMPARE(returned, 1);
    // A sub-level inside Browse has Back, with no other page named.
    catalog.openSubmission(page, false);
    QVERIFY(catalog.canBack());
    QVERIFY(catalog.backTarget().isEmpty());
    catalog.back();
    QVERIFY(!catalog.canBack());
    QCOMPARE(returned, 1);
}
