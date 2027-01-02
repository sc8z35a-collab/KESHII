# every 3 s: what a is at, what it could do towards b and how strongly it pulls
p='/home/user/KESHII/native/tests/test_strangers.cpp'
s=open(p).read()
s=s.replace("was = k, wasWho = w;",'''was = k, wasWho = w;
                    if (loud && i % 180 == 90) {
                        std::vector<Offer> of; s.offers(*pa, of), s.prospects(*pa, of);
                        std::vector<std::pair<float, std::string>> v;
                        for (auto& o : of) v.push_back({pa->will.pull(pa->e.mind, o), std::string(will::name(o.deed)) + (o.who == ib ? "*" : "")});
                        std::sort(v.rbegin(), v.rend());
                        const Glimpse* g = pa->regards(ib);
                        char q[300]; snprintf(q, 300, "\\n      %4.1f %s nap%.0f seen%d sure %.2f need %.2f thr %.2f feel %d %.2f |", double(t), pa->will.busy ? will::name(pa->will.now.deed) : "-", double(pa->will.nap), int(s.seen(*pa, s.boxOf(*pb).c)), g ? double(g->sure) : -1., g ? double(g->plight()) : 0., g ? double(g->threat) : 0., int(pa->heart.feel), double(pa->heart.power)); tale += q;
                        for (size_t j = 0; j < v.size() && j < 9; j++) { snprintf(q, 300, " %s %.2f", v[j].second.c_str(), double(v[j].first)); tale += q; }
                    }''',1)
s=s.replace('put(90000 + uint64_t(seed) * 977,','if (argc > 4 && (site != atoi(argv[4]) || (argc > 5 && c != atoi(argv[5])))) continue; Actor& a = put(90000 + uint64_t(seed) * 977,').replace("Actor& a = if","if")
open('/tmp/claude-0/s/409333587856/scratchpad/dbg2.cpp','w').write(s)
